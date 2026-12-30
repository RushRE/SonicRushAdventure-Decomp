#include <menu/characterSelectMenu.h>
#include <menu/stageClear.h>
#include <game/audio/sysSound.h>
#include <game/file/archiveFile.h>
#include <game/game/gameState.h>
#include <game/graphics/background.h>
#include <game/graphics/drawFadeTask.h>
#include <game/graphics/paletteAnimation.h>
#include <game/graphics/renderCore.h>
#include <game/graphics/spriteUnknown.h>
#include <game/graphics/vramSystem.h>
#include <game/input/padInput.h>
#include <game/input/touchField.h>
#include <game/input/touchInput.h>
#include <game/math/interpolate.h>
#include <game/system/allocator.h>
#include <game/system/task.h>
#include <stage/player/player.h>

// --------------------
// CONSTANTS
// --------------------

// files of bb/dmcs_lang.bb: the text in each language, by OSLanguage, and the archive with the rest
#define DMCS_FILE_ARCHIVE 6

// files of that archive. The two portraits' palettes follow the background
#define ARCHIVE_FILE_PORTRAITS  0
#define ARCHIVE_FILE_BACKGROUND 1
#define ARCHIVE_FILE_PALETTES   2

// files of bb/nl.bb
#define NL_FILE_BACK_BUTTON 1
#define NL_FILE_CURSOR      9

#define CHARACTER_SELECT_COUNT 2

#define PORTRAIT_SPACING     88
#define PORTRAIT_LEFT_X      0x30
#define PORTRAIT_Y           0x38
#define PORTRAIT_WIDTH       0x48
#define PORTRAIT_HEIGHT      0x70
#define PORTRAIT_PALETTE_SIZE 0x200
#define CURSOR_Y             0xA1
#define NAME_X               0x2C
#define NAME_Y               0x98
#define NAME_RAISE_MAX       FLOAT_TO_FX32(3.0) // the name of the chosen character comes out of its place, up and to the left
#define NAME_RAISE_SPEED     FLOAT_TO_FX32(0.33331)
#define TITLE_X              0x80
#define TITLE_Y              0x20
#define TITLE_HIDDEN_Y       0xE0
#define BACK_BUTTON_X        0x10
#define BACK_BUTTON_Y        0xB0

#define SLIDE_DURATION       16
#define SLIDE_OUT_DELAY      4
#define SLIDE_IN_CURVE       FLOAT_TO_FX32(2.0)
#define SHOW_SELECTION_TIME  0x20 // frames
#define MUSIC_FADE_TIME      12

#define PRIORITY_MAIN    (TASK_PRIORITY_UPDATE_LIST_START + 0x3002)
#define PRIORITY_ANIMATE (TASK_PRIORITY_UPDATE_LIST_START + 0x3041)
#define PRIORITY_SLIDE   (TASK_PRIORITY_UPDATE_LIST_START + 0x3061)
#define PRIORITY_DRAW    (TASK_PRIORITY_UPDATE_LIST_START + 0x3081)

// --------------------
// ENUMS
// --------------------

enum CharacterSelectTextAnim_
{
    TEXT_ANI_SONIC,
    TEXT_ANI_SONIC_CHOSEN,
    TEXT_ANI_SONIC_DECIDED,
    TEXT_ANI_BLAZE,
    TEXT_ANI_BLAZE_CHOSEN,
    TEXT_ANI_BLAZE_DECIDED,
    TEXT_ANI_TITLE,
};

enum CharacterSelectPaletteAnim_
{
    PALETTE_ANI_IDLE,
    PALETTE_ANI_CHOSEN,
    PALETTE_ANI_DECIDED,
};

enum CharacterSelectBackButtonAnim_
{
    BACKBUTTON_ANI_IDLE,
    BACKBUTTON_ANI_HELD,
};

// --------------------
// STRUCTS
// --------------------

typedef struct CharacterSelectMenuButton_
{
    TouchArea touchArea;
    AnimatorSprite animator;
} CharacterSelectMenuButton;

typedef struct CharacterSelectMenu_
{
    CharacterSelectMenuAssets *assets;
    Background background;
    AnimatorSprite aniTitle;
    AnimatorSprite aniCursor;
    AnimatorSprite aniName[CHARACTER_SELECT_COUNT];
    CharacterSelectMenuButton portrait[CHARACTER_SELECT_COUNT];
    CharacterSelectMenuButton backButton;
    PaletteAnimator aniPalette[CHARACTER_SELECT_COUNT];
    CharacterSelectMenuSelection selection;
    BOOL useEngineB;
    TouchField touchField;
    s32 timer;
    CharacterSelectMenuFlags flags;
    s16 nameRaise;
    s16 nameRaiseSpeed;
} CharacterSelectMenu;

typedef struct CharacterSelectMenuSlide_ CharacterSelectMenuSlide;

typedef void (*CharacterSelectMenuSlideCallback)(CharacterSelectMenuSlide *work, Task *context);

// Moves a value from one to another
struct CharacterSelectMenuSlide_
{
    void *value;
    s16 size; // of the value, in bytes: 2 or 4
    s16 start;
    s16 end;
    u16 delay;
    u16 timer;
    u16 duration;
    s16 curve;
    CharacterSelectMenuSlideCallback callback; // when it ends
    Task *context;
};

// --------------------
// VARIABLES
// --------------------

static Task *CharacterSelectMenu__Singleton;

static const char aBbDmcsLangBb[] = "/bb/dmcs_lang.bb";
static const char aBbNlBb_2[]     = "/bb/nl.bb";

// --------------------
// FUNCTION DECLS
// --------------------

static void CharacterSelectMenu__Destructor(Task *task);
static void CharacterSelectMenu__OnSlidIn(CharacterSelectMenuSlide *slide, Task *task);
static void CharacterSelectMenu__OnSlidOut(CharacterSelectMenuSlide *slide, Task *task);
static void CharacterSelectMenu__Select(CharacterSelectMenuSelection selection);
static void CharacterSelectMenu__StartExit(void);
static void CharacterSelectMenu__SlideIn(Task *task);
static void CharacterSelectMenu__SlideOut(Task *task);
static void CharacterSelectMenu__TouchCallback_BackButton(TouchAreaResponse *response, TouchArea *area, void *userData);
static void CharacterSelectMenu__TouchCallback_Character(TouchAreaResponse *response, TouchArea *area, void *userData);
static void CharacterSelectMenu__SetNameAnimations(BOOL decided);
static Task *CharacterSelectMenuSlide__Create(void *value, s16 size, s16 start, s16 end, u16 delay, u16 duration, s16 curve, CharacterSelectMenuSlideCallback callback, Task *context);
static void CharacterSelectMenuSlide__Destructor(Task *task);
static void CharacterSelectMenuSlide__Main(void);
static BOOL CharacterSelectMenuSlide__IsSkipHeld(void);
static void CharacterSelectMenu__Main(void);
static void CharacterSelectMenu__Main_InitGraphics(void);
static void CharacterSelectMenu__Main_Show(void);
static void CharacterSelectMenu__Main_Draw(void);
static void CharacterSelectMenu__Main_Open(void);
static void CharacterSelectMenu__Main_Animate(void);
static void CharacterSelectMenu__Main_Selecting(void);
static void CharacterSelectMenu__Main_ShowSelection(void);
static void CharacterSelectMenu__Main_StartFade(void);
static void CharacterSelectMenu__Main_WaitFade(void);

// --------------------
// INLINE FUNCTIONS
// --------------------

#ifdef NON_MATCHING
// Starts the fade of a menu that ends: of an engine alone, or of both and the music
RUSH_INLINE DrawFadeTask *StartExitFade(CharacterSelectMenu *work, u16 engineA, u16 engineB, u16 reverse)
{
    if ((work->flags & (engineA | engineB)) == 0)
        return NULL;

    DrawFadeTask *fade = CreateDrawFadeTask((work->flags & reverse) != 0 ? DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED | DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS : DRAW_FADE_TASK_FLAG_DESTROY_ON_FINISHED,
                                            FLOAT_TO_FX32(1.0));

    if ((work->flags & engineA) != 0 && (work->flags & engineB) == 0)
        fade->flags = DRAW_FADE_TASK_FLAG_ENGINEA_ONLY;
    else if ((work->flags & engineA) == 0 && (work->flags & engineB) != 0)
        fade->flags = DRAW_FADE_TASK_FLAG_ENGINEB_ONLY;
    else
        FadeSysTrack(MUSIC_FADE_TIME);

    return fade;
}
#endif

// --------------------
// FUNCTIONS
// --------------------

#include <nitro/code16.h>
// Loads what the menu shows, in the game's language.
NONMATCH_FUNC CharacterSelectMenuAssets *CharacterSelectMenu__LoadAssets(void)
{
#ifdef NON_MATCHING
    CharacterSelectMenuAssets *assets = HeapAllocHead(HEAP_SYSTEM, sizeof(CharacterSelectMenuAssets));
    MI_CpuClear16(assets, sizeof(*assets));

    assets->archive       = ArchiveFile__Load(aBbDmcsLangBb, DMCS_FILE_ARCHIVE, NULL, ARCHIVEFILE_FLAG_IS_COMPRESSED, NULL);
    assets->sprBackButton = ArchiveFile__Load(aBbNlBb_2, NL_FILE_BACK_BUTTON, NULL, ARCHIVEFILE_FLAG_NONE, NULL);
    assets->sprCursor     = ArchiveFile__Load(aBbNlBb_2, NL_FILE_CURSOR, NULL, ARCHIVEFILE_FLAG_NONE, NULL);
    assets->sprText       = ArchiveFile__Load(aBbDmcsLangBb, GetGameLanguage(), NULL, ARCHIVEFILE_FLAG_NONE, NULL);

    return assets;
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #4
	mov r0, #0x1c
	bl _AllocHeadHEAP_SYSTEM
	mov r4, r0
	mov r0, #0
	mov r1, r4
	mov r2, #0x1c
	bl MIi_CpuClear16
	mov r2, #0
	ldr r0, =aBbDmcsLangBb
	str r2, [sp]
	mov r1, #6
	mov r3, #1
	bl ArchiveFile__Load
	str r0, [r4]
	mov r2, #0
	ldr r0, =aBbNlBb_2
	str r2, [sp]
	mov r1, #1
	mov r3, r2
	bl ArchiveFile__Load
	str r0, [r4, #4]
	mov r2, #0
	ldr r0, =aBbNlBb_2
	str r2, [sp]
	mov r1, #9
	mov r3, r2
	bl ArchiveFile__Load
	str r0, [r4, #8]
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	cmp r0, #5
	bhi _0215FB74
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_0215FB60:
	.hword _0215FB6C - _0215FB60 - 2
	.hword _0215FB6C - _0215FB60 - 2
	.hword _0215FB6C - _0215FB60 - 2
	.hword _0215FB6C - _0215FB60 - 2
	.hword _0215FB6C - _0215FB60 - 2
	.hword _0215FB6C - _0215FB60 - 2
_0215FB6C:
	bl RenderCore_GetLanguagePtr
	ldrb r1, [r0, #0]
	b _0215FB76
_0215FB74:
	mov r1, #1
_0215FB76:
	mov r2, #0
	ldr r0, =aBbDmcsLangBb
	mov r3, r2
	str r2, [sp]
	bl ArchiveFile__Load
	str r0, [r4, #0xc]
	mov r0, r4
	add sp, #4
	pop {r3, r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void CharacterSelectMenu__ReleaseAssets(CharacterSelectMenuAssets *assets)
{
#ifdef NON_MATCHING
    HeapFree(HEAP_USER, assets->archive);
    assets->archive = NULL;

    HeapFree(HEAP_USER, assets->sprBackButton);
    assets->sprBackButton = NULL;

    HeapFree(HEAP_USER, assets->sprCursor);
    assets->sprCursor = NULL;

    HeapFree(HEAP_USER, assets->sprText);
    assets->sprText = NULL;

    HeapFree(HEAP_SYSTEM, assets);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r7, r0
	mov r5, r7
	mov r0, #0x10
	beq _0215FBB0
	mov r4, r7
	mov r6, #0
	add r4, #0x10
_0215FBA4:
	ldr r0, [r5, #0]
	bl _FreeHEAP_USER
	stmia r5!, {r6}
	cmp r5, r4
	bne _0215FBA4
_0215FBB0:
	mov r0, r7
	bl _FreeHEAP_SYSTEM
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Starts the menu in one of the engines.
NONMATCH_FUNC void CharacterSelectMenu__Create(CharacterSelectMenuAssets *assets, BOOL useEngineB, CharacterSelectMenuFlags flags)
{
#ifdef NON_MATCHING
    CharacterSelectMenu__Singleton = TaskCreate(CharacterSelectMenu__Main, CharacterSelectMenu__Destructor, TASK_FLAG_NONE, 0, PRIORITY_MAIN, TASK_GROUP(0), CharacterSelectMenu);
    assets->selection              = CHARACTERSELECTMENU_SELECTION_NONE;

    CharacterSelectMenu *work = TaskGetWork(CharacterSelectMenu__Singleton, CharacterSelectMenu);
    TaskInitWork16(work);

    work->assets     = assets;
    work->useEngineB = useEngineB;
    work->flags      = flags;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r5, r0
	ldr r0, =0x00003002
	mov r7, r2
	str r0, [sp]
	mov r2, #0
	mov r6, r1
	ldr r0, =0x0000041C
	str r2, [sp, #4]
	str r0, [sp, #8]
	ldr r0, =CharacterSelectMenu__Main
	ldr r1, =CharacterSelectMenu__Destructor
	mov r3, r2
	bl TaskCreate_
	ldr r1, =CharacterSelectMenu__Singleton
	str r0, [r1]
	mov r0, #0
	str r0, [r5, #0x10]
	ldr r0, [r1, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r2, =0x0000041C
	mov r0, #0
	mov r1, r4
	bl MIi_CpuClear16
	mov r0, #0xfd
	str r5, [r4]
	lsl r0, r0, #2
	str r6, [r4, r0]
	add r0, #0x20
	strh r7, [r4, r0]
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC BOOL CharacterSelectMenu__IsFinished(CharacterSelectMenuAssets *assets)
{
#ifdef NON_MATCHING
    return CharacterSelectMenu__GetSelection(assets) != CHARACTERSELECTMENU_SELECTION_NONE;
#else
    // clang-format off
	push {r3, lr}
	bl CharacterSelectMenu__GetSelection
	cmp r0, #0
	beq _0215FC26
	mov r0, #1
	pop {r3, pc}
_0215FC26:
	mov r0, #0
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC CharacterSelectMenuSelection CharacterSelectMenu__GetSelection(CharacterSelectMenuAssets *assets)
{
#ifdef NON_MATCHING
    return assets->selection;
#else
    // clang-format off
	ldr r0, [r0, #0x10]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void CharacterSelectMenu__SetCallback(CharacterSelectMenuAssets *assets, CharacterSelectMenuCallback callback, void *context)
{
#ifdef NON_MATCHING
    assets->callback = callback;
    assets->context  = context;
#else
    // clang-format off
	str r1, [r0, #0x14]
	str r2, [r0, #0x18]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void CharacterSelectMenu__Destructor(Task *task)
{
#ifdef NON_MATCHING
    CharacterSelectMenu *work = TaskGetWork(task, CharacterSelectMenu);

    AnimatorSprite__Release(&work->aniTitle);
    AnimatorSprite__Release(&work->aniCursor);

    for (u32 i = 0; i < CHARACTER_SELECT_COUNT; i++)
    {
        AnimatorSprite__Release(&work->aniName[i]);
    }

    for (u32 i = 0; i < CHARACTER_SELECT_COUNT; i++)
    {
        AnimatorSprite__Release(&work->portrait[i].animator);
    }

    AnimatorSprite__Release(&work->backButton.animator);

    for (u32 i = 0; i < CHARACTER_SELECT_COUNT; i++)
    {
        ReleasePaletteAnimator(&work->aniPalette[i]);
    }

    CharacterSelectMenu__Singleton = NULL;
#else
    // clang-format off
	push {r4, r5, r6, lr}
	bl GetTaskWork_
	mov r6, r0
	add r0, #0x4c
	bl AnimatorSprite__Release
	mov r0, r6
	add r0, #0xb0
	bl AnimatorSprite__Release
	mov r0, #0x45
	lsl r0, r0, #2
	mov r4, #0
	add r5, r6, r0
_0215FC56:
	mov r0, r5
	bl AnimatorSprite__Release
	add r4, r4, #1
	add r5, #0x64
	cmp r4, #2
	blo _0215FC56
	mov r0, #0x77
	lsl r0, r0, #2
	mov r5, #0
	add r4, r6, r0
_0215FC6C:
	mov r0, r4
	add r0, #0x38
	bl AnimatorSprite__Release
	add r5, r5, #1
	add r4, #0x9c
	cmp r5, #2
	blo _0215FC6C
	mov r0, #0xd3
	lsl r0, r0, #2
	add r0, r6, r0
	bl AnimatorSprite__Release
	mov r0, #0x3b
	lsl r0, r0, #4
	mov r4, #0
	add r5, r6, r0
_0215FC8E:
	mov r0, r5
	bl ReleasePaletteAnimator
	add r4, r4, #1
	add r5, #0x20
	cmp r4, #2
	blo _0215FC8E
	ldr r0, =CharacterSelectMenu__Singleton
	mov r1, #0
	str r1, [r0]
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Everything is in its place: the cursor and the back button show, and the menu opens.
NONMATCH_FUNC void CharacterSelectMenu__OnSlidIn(CharacterSelectMenuSlide *slide, Task *task)
{
#ifdef NON_MATCHING
    CharacterSelectMenu *work = TaskGetWork(CharacterSelectMenu__Singleton, CharacterSelectMenu);

    work->aniCursor.flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;

    if ((work->flags & CHARACTERSELECTMENU_FLAG_NO_CANCEL) == 0)
        work->backButton.animator.flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;

    work->nameRaiseSpeed = NAME_RAISE_SPEED;
    CharacterSelectMenu__SetNameAnimations(FALSE);
    SetTaskMainEvent(task, CharacterSelectMenu__Main_Open);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r0, =CharacterSelectMenu__Singleton
	mov r4, r1
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, r0
	add r1, #0xec
	ldr r3, [r1, #0]
	mov r2, #1
	mov r1, r0
	bic r3, r2
	add r1, #0xec
	str r3, [r1]
	ldr r3, =0x00000414
	mov r1, #0x80
	ldrh r5, [r0, r3]
	tst r1, r5
	bne _0215FCDA
	mov r1, r3
	sub r1, #0x8c
	ldr r1, [r0, r1]
	sub r3, #0x8c
	bic r1, r2
	str r1, [r0, r3]
_0215FCDA:
	ldr r2, =0x00000555
	ldr r1, =0x00000418
	strh r2, [r0, r1]
	mov r0, #0
	bl CharacterSelectMenu__SetNameAnimations
	ldr r1, =CharacterSelectMenu__Main_Open
	mov r0, r4
	bl SetTaskMainEvent
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void CharacterSelectMenu__OnSlidOut(CharacterSelectMenuSlide *slide, Task *task)
{
#ifdef NON_MATCHING
    SetTaskMainEvent(task, CharacterSelectMenu__Main_WaitFade);
#else
    // clang-format off
	ldr r3, =SetTaskMainEvent
	mov r0, r1
	ldr r1, =CharacterSelectMenu__Main_WaitFade
	bx r3
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The character is decided, or the menu cancelled.
NONMATCH_FUNC void CharacterSelectMenu__Select(CharacterSelectMenuSelection selection)
{
#ifdef NON_MATCHING
    CharacterSelectMenu *work = TaskGetWork(CharacterSelectMenu__Singleton, CharacterSelectMenu);

    work->selection = selection;

    switch (selection)
    {
        case CHARACTERSELECTMENU_SELECTION_DECIDED:
            work->timer = 0;
            SetCurrentTaskMainEvent(CharacterSelectMenu__Main_ShowSelection);
            PlaySysMenuNavSfx(SYSSOUND_MENUNAV_DECIDE);

            if (work->assets->callback != NULL)
                work->assets->callback(CHARACTERSELECTMENU_EVENT_DECIDED, 0, work->assets->context);
            break;

        case CHARACTERSELECTMENU_SELECTION_CANCELLED:
            work->aniCursor.flags |= ANIMATOR_FLAG_DISABLE_DRAW;
            work->backButton.animator.flags |= ANIMATOR_FLAG_DISABLE_DRAW;
            PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CANCEL);

            if (work->assets->callback != NULL)
                work->assets->callback(CHARACTERSELECTMENU_EVENT_CANCELLED, 0, work->assets->context);

            CharacterSelectMenu__StartExit();
            break;
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, =CharacterSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r2, #0x3f
	mov r4, r0
	lsl r2, r2, #4
	str r5, [r4, r2]
	cmp r5, #1
	beq _0215FD32
	cmp r5, #2
	beq _0215FD56
	pop {r3, r4, r5, pc}
_0215FD32:
	mov r0, #0
	add r2, #0x20
	str r0, [r4, r2]
	ldr r0, =CharacterSelectMenu__Main_ShowSelection
	bl SetCurrentTaskMainEvent
	mov r0, #0
	bl PlaySysMenuNavSfx
	ldr r2, [r4, #0]
	ldr r3, [r2, #0x14]
	cmp r3, #0
	beq _0215FD8A
	mov r0, #0
	ldr r2, [r2, #0x18]
	mov r1, r0
	blx r3
	pop {r3, r4, r5, pc}
_0215FD56:
	add r0, #0xec
	ldr r1, [r0, #0]
	mov r0, #1
	mov r3, r1
	mov r1, r4
	orr r3, r0
	add r1, #0xec
	str r3, [r1]
	mov r1, r2
	sub r1, #0x68
	ldr r1, [r4, r1]
	sub r2, #0x68
	orr r1, r0
	str r1, [r4, r2]
	bl PlaySysMenuNavSfx
	ldr r2, [r4, #0]
	ldr r3, [r2, #0x14]
	cmp r3, #0
	beq _0215FD86
	ldr r2, [r2, #0x18]
	mov r0, #1
	mov r1, #0
	blx r3
_0215FD86:
	bl CharacterSelectMenu__StartExit
_0215FD8A:
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Fades out if the flags ask for it, or else everything slides out.
NONMATCH_FUNC void CharacterSelectMenu__StartExit(void)
{
#ifdef NON_MATCHING
    CharacterSelectMenu *work = TaskGetWork(CharacterSelectMenu__Singleton, CharacterSelectMenu);
    DrawFadeTask *fade        = NULL;

    switch (work->selection)
    {
        case CHARACTERSELECTMENU_SELECTION_DECIDED:
            fade = StartExitFade(work, CHARACTERSELECTMENU_FLAG_FADE_ENGINE_A_ON_DECIDE, CHARACTERSELECTMENU_FLAG_FADE_ENGINE_B_ON_DECIDE, CHARACTERSELECTMENU_FLAG_REVERSE_FADE_ON_DECIDE);
            break;

        case CHARACTERSELECTMENU_SELECTION_CANCELLED:
            fade = StartExitFade(work, CHARACTERSELECTMENU_FLAG_FADE_ENGINE_A_ON_CANCEL, CHARACTERSELECTMENU_FLAG_FADE_ENGINE_B_ON_CANCEL, CHARACTERSELECTMENU_FLAG_REVERSE_FADE_ON_CANCEL);
            break;
    }

    if (fade != NULL)
    {
        SetCurrentTaskMainEvent(CharacterSelectMenu__Main_StartFade);
    }
    else
    {
        CharacterSelectMenu__SlideOut(GetCurrentTask());
        SetCurrentTaskMainEvent(NULL);
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	ldr r0, =CharacterSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r5, r0
	mov r0, #0x3f
	lsl r0, r0, #4
	ldr r1, [r5, r0]
	mov r4, #0
	cmp r1, #1
	beq _0215FDB2
	cmp r1, #2
	beq _0215FE0A
	b _0215FE60
_0215FDB2:
	add r0, #0x24
	ldrh r1, [r5, r0]
	mov r0, #6
	tst r0, r1
	beq _0215FE60
	mov r0, #0x20
	tst r0, r1
	beq _0215FDC6
	mov r0, #5
	b _0215FDC8
_0215FDC6:
	mov r0, #4
_0215FDC8:
	lsl r0, r0, #0x10
	mov r1, #1
	lsr r0, r0, #0x10
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
	mov r4, r0
	ldr r0, =0x00000414
	ldrh r2, [r5, r0]
	mov r0, #2
	mov r3, r2
	and r3, r0
	beq _0215FDF0
	mov r0, #4
	mov r1, r2
	tst r1, r0
	bne _0215FDF0
	add r0, #0xfc
	strh r0, [r4, #8]
	b _0215FE60
_0215FDF0:
	cmp r3, #0
	bne _0215FE02
	mov r0, #4
	mov r1, r2
	tst r1, r0
	beq _0215FE02
	lsl r0, r0, #7
	strh r0, [r4, #8]
	b _0215FE60
_0215FE02:
	mov r0, #0xc
	bl FadeSysTrack
	b _0215FE60
_0215FE0A:
	add r0, #0x24
	ldrh r1, [r5, r0]
	mov r0, #0x18
	tst r0, r1
	beq _0215FE60
	mov r0, #0x40
	tst r0, r1
	beq _0215FE1E
	mov r0, #5
	b _0215FE20
_0215FE1E:
	mov r0, #4
_0215FE20:
	lsl r0, r0, #0x10
	mov r1, #1
	lsr r0, r0, #0x10
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
	mov r4, r0
	ldr r0, =0x00000414
	ldrh r2, [r5, r0]
	mov r0, #8
	mov r3, r2
	and r3, r0
	beq _0215FE48
	mov r0, #0x10
	mov r1, r2
	tst r1, r0
	bne _0215FE48
	add r0, #0xf0
	strh r0, [r4, #8]
	b _0215FE60
_0215FE48:
	cmp r3, #0
	bne _0215FE5A
	mov r0, #0x10
	mov r1, r2
	tst r1, r0
	beq _0215FE5A
	lsl r0, r0, #5
	strh r0, [r4, #8]
	b _0215FE60
_0215FE5A:
	mov r0, #0xc
	bl FadeSysTrack
_0215FE60:
	cmp r4, #0
	beq _0215FE6C
	ldr r0, =CharacterSelectMenu__Main_StartFade
	bl SetCurrentTaskMainEvent
	pop {r3, r4, r5, pc}
_0215FE6C:
	bl GetCurrentTask
	bl CharacterSelectMenu__SlideOut
	mov r0, #0
	bl SetCurrentTaskMainEvent
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void CharacterSelectMenu__SlideIn(Task *task)
{
#ifdef NON_MATCHING
    CharacterSelectMenu *work = TaskGetWork(CharacterSelectMenu__Singleton, CharacterSelectMenu);

    CharacterSelectMenuSlide__Create(&VRAMSystem__GFXControl[work->useEngineB]->bgPosition[BACKGROUND_2].y, sizeof(s16), -HW_LCD_HEIGHT, 0, 0, SLIDE_DURATION, SLIDE_IN_CURVE, NULL, NULL);
    CharacterSelectMenuSlide__Create(&work->aniTitle.pos.y, sizeof(s16), TITLE_HIDDEN_Y, TITLE_Y, 0, SLIDE_DURATION, SLIDE_IN_CURVE, NULL, NULL);

    for (u32 i = 0; i < CHARACTER_SELECT_COUNT; i++)
    {
        CharacterSelectMenuSlide__Create(&work->portrait[i].animator.pos.y, sizeof(s16), HW_LCD_HEIGHT, 0, 0, SLIDE_DURATION, SLIDE_IN_CURVE, NULL, NULL);
    }

    // It stays where it is: this one is for its callback
    CharacterSelectMenuSlide__Create(&work->backButton.animator.pos.y, sizeof(s16), BACK_BUTTON_Y, BACK_BUTTON_Y, 0, SLIDE_DURATION, SLIDE_IN_CURVE, CharacterSelectMenu__OnSlidIn, task);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x18
	str r0, [sp, #0x14]
	ldr r0, =CharacterSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r3, #0
	mov r7, r0
	str r3, [sp]
	mov r0, #0x10
	str r0, [sp, #4]
	lsl r0, r0, #9
	str r0, [sp, #8]
	str r3, [sp, #0xc]
	mov r0, #0xfd
	str r3, [sp, #0x10]
	lsl r0, r0, #2
	ldr r0, [r7, r0]
	lsl r1, r0, #2
	ldr r0, =VRAMSystem__GFXControl
	ldr r0, [r0, r1]
	mov r1, #2
	mov r2, r1
	add r0, #0xa
	sub r2, #0xc2
	bl CharacterSelectMenuSlide__Create
	mov r1, #0
	str r1, [sp]
	mov r0, #0x10
	str r0, [sp, #4]
	lsl r0, r0, #9
	str r0, [sp, #8]
	str r1, [sp, #0xc]
	mov r0, r7
	str r1, [sp, #0x10]
	add r0, #0x56
	mov r1, #2
	mov r2, #0xe0
	mov r3, #0x20
	bl CharacterSelectMenuSlide__Create
	mov r0, #0x77
	mov r4, #0
	lsl r0, r0, #2
	add r5, r7, r0
	mov r6, r4
_0215FEE8:
	str r6, [sp]
	mov r0, #0x10
	str r0, [sp, #4]
	lsl r0, r0, #9
	str r0, [sp, #8]
	mov r0, r5
	str r6, [sp, #0xc]
	add r0, #0x42
	mov r1, #2
	mov r2, #0xc0
	mov r3, r6
	str r6, [sp, #0x10]
	bl CharacterSelectMenuSlide__Create
	add r4, r4, #1
	add r5, #0x9c
	cmp r4, #2
	blo _0215FEE8
	mov r0, #0
	str r0, [sp]
	mov r0, #0x10
	str r0, [sp, #4]
	lsl r0, r0, #9
	str r0, [sp, #8]
	ldr r0, =CharacterSelectMenu__OnSlidIn
	mov r2, #0xb0
	str r0, [sp, #0xc]
	ldr r0, [sp, #0x14]
	mov r1, #2
	str r0, [sp, #0x10]
	ldr r0, =0x00000356
	mov r3, r2
	add r0, r7, r0
	bl CharacterSelectMenuSlide__Create
	add sp, #0x18
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void CharacterSelectMenu__SlideOut(Task *task)
{
#ifdef NON_MATCHING
    CharacterSelectMenu *work = TaskGetWork(CharacterSelectMenu__Singleton, CharacterSelectMenu);

    CharacterSelectMenuSlide__Create(&work->backButton.animator.pos.y, sizeof(s16), BACK_BUTTON_Y, BACK_BUTTON_Y, 0, SLIDE_DURATION, 0, NULL, NULL);

    for (u32 i = 0; i < CHARACTER_SELECT_COUNT; i++)
    {
        CharacterSelectMenuSlide__Create(&work->portrait[i].animator.pos.y, sizeof(s16), 0, HW_LCD_HEIGHT, SLIDE_OUT_DELAY, SLIDE_DURATION, 0, NULL, NULL);
    }

    CharacterSelectMenuSlide__Create(&work->aniTitle.pos.y, sizeof(s16), TITLE_Y, TITLE_HIDDEN_Y, SLIDE_OUT_DELAY, SLIDE_DURATION, 0, NULL, NULL);
    CharacterSelectMenuSlide__Create(&VRAMSystem__GFXControl[work->useEngineB]->bgPosition[BACKGROUND_2].y, sizeof(s16), 0, -HW_LCD_HEIGHT, SLIDE_OUT_DELAY, SLIDE_DURATION, 0,
                                     CharacterSelectMenu__OnSlidOut, task);

    work->aniCursor.flags |= ANIMATOR_FLAG_DISABLE_DRAW;
    work->backButton.animator.flags |= ANIMATOR_FLAG_DISABLE_DRAW;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x18
	str r0, [sp, #0x14]
	ldr r0, =CharacterSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0
	mov r7, r0
	mov r2, #0xb0
	str r1, [sp]
	mov r0, #0x10
	str r0, [sp, #4]
	str r1, [sp, #8]
	ldr r0, =0x00000356
	str r1, [sp, #0xc]
	str r1, [sp, #0x10]
	add r0, r7, r0
	mov r1, #2
	mov r3, r2
	bl CharacterSelectMenuSlide__Create
	mov r0, #0x77
	mov r4, #0
	lsl r0, r0, #2
	add r5, r7, r0
	mov r6, r4
_0215FF7A:
	mov r0, #4
	str r0, [sp]
	mov r0, #0x10
	str r0, [sp, #4]
	str r6, [sp, #8]
	mov r0, r5
	str r6, [sp, #0xc]
	add r0, #0x42
	mov r1, #2
	mov r2, r6
	mov r3, #0xc0
	str r6, [sp, #0x10]
	bl CharacterSelectMenuSlide__Create
	add r4, r4, #1
	add r5, #0x9c
	cmp r4, #2
	blo _0215FF7A
	mov r1, #4
	str r1, [sp]
	mov r1, #0x10
	str r1, [sp, #4]
	mov r1, #0
	mov r0, r7
	str r1, [sp, #8]
	add r0, #0x4c
	str r1, [sp, #0xc]
	str r1, [sp, #0x10]
	add r0, #0xa
	mov r1, #2
	mov r2, #0x20
	mov r3, #0xe0
	bl CharacterSelectMenuSlide__Create
	mov r0, #4
	str r0, [sp]
	mov r0, #0x10
	str r0, [sp, #4]
	mov r2, #0
	ldr r0, =CharacterSelectMenu__OnSlidOut
	str r2, [sp, #8]
	str r0, [sp, #0xc]
	ldr r0, [sp, #0x14]
	str r0, [sp, #0x10]
	mov r0, #0xfd
	lsl r0, r0, #2
	ldr r0, [r7, r0]
	lsl r1, r0, #2
	ldr r0, =VRAMSystem__GFXControl
	ldr r0, [r0, r1]
	mov r1, #2
	mov r3, r1
	add r0, #0xa
	sub r3, #0xc2
	bl CharacterSelectMenuSlide__Create
	mov r2, r7
	add r2, #0xb0
	ldr r1, [r2, #0x3c]
	mov r0, #1
	orr r1, r0
	str r1, [r2, #0x3c]
	mov r1, #0xe2
	lsl r1, r1, #2
	ldr r2, [r7, r1]
	orr r0, r2
	str r0, [r7, r1]
	add sp, #0x18
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void CharacterSelectMenu__TouchCallback_BackButton(TouchAreaResponse *response, TouchArea *area, void *userData)
{
#ifdef NON_MATCHING
    CharacterSelectMenuButton *button = (CharacterSelectMenuButton *)area;
    TouchAreaResponseFlags flags      = area->responseFlags;

    switch (response->flags)
    {
        case TOUCHAREA_RESPONSE_ENTERED_AREA_2:
            if ((flags & TOUCHAREA_RESPONSE_CHECK_RECT2) == 0)
            {
                AnimatorSprite__SetAnimation(&button->animator, BACKBUTTON_ANI_HELD);
                PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
            }
            break;

        case TOUCHAREA_RESPONSE_20000:
            if ((flags & TOUCHAREA_RESPONSE_CHECK_RECT2) == 0)
                AnimatorSprite__SetAnimation(&button->animator, BACKBUTTON_ANI_IDLE);
            break;

        case TOUCHAREA_RESPONSE_EXITED_AREA_ALT:
            if ((flags & TOUCHAREA_RESPONSE_20) != 0 && (flags & TOUCHAREA_RESPONSE_CHECK_RECT2) == 0)
            {
                AnimatorSprite__SetAnimation(&button->animator, BACKBUTTON_ANI_HELD);
                CharacterSelectMenu__Select(CHARACTERSELECTMENU_SELECTION_CANCELLED);
            }
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	mov r3, #1
	ldr r4, [r0, #0]
	lsl r3, r3, #0x10
	ldr r2, [r1, #0x14]
	cmp r4, r3
	beq _02160030
	lsl r0, r3, #1
	cmp r4, r0
	beq _02160048
	lsl r0, r3, #8
	cmp r4, r0
	beq _0216005A
	pop {r4, pc}
_02160030:
	lsr r0, r3, #5
	tst r0, r2
	bne _02160078
	add r1, #0x38
	mov r0, r1
	mov r1, #1
	bl AnimatorSprite__SetAnimation
	mov r0, #2
	bl PlaySysMenuNavSfx
	pop {r4, pc}
_02160048:
	lsr r0, r3, #5
	tst r0, r2
	bne _02160078
	add r1, #0x38
	mov r0, r1
	mov r1, #0
	bl AnimatorSprite__SetAnimation
	pop {r4, pc}
_0216005A:
	mov r0, #0x20
	mov r3, r2
	tst r3, r0
	beq _02160078
	lsl r0, r0, #6
	tst r0, r2
	bne _02160078
	add r1, #0x38
	mov r0, r1
	mov r1, #1
	bl AnimatorSprite__SetAnimation
	mov r0, #2
	bl CharacterSelectMenu__Select
_02160078:
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The first touch chooses the character, the next one decides it.
NONMATCH_FUNC void CharacterSelectMenu__TouchCallback_Character(TouchAreaResponse *response, TouchArea *area, void *userData)
{
#ifdef NON_MATCHING
    u32 character = (u32)userData;

    switch (response->flags)
    {
        case TOUCHAREA_RESPONSE_40000:
            CharacterSelectMenu__Select(CHARACTERSELECTMENU_SELECTION_DECIDED);
            CharacterSelectMenu__SetNameAnimations(TRUE);
            break;

        case TOUCHAREA_RESPONSE_ENTERED_AREA_ALT: {
            CharacterSelectMenu *work = TaskGetWork(CharacterSelectMenu__Singleton, CharacterSelectMenu);

            if (character != gameState.characterID[0])
            {
                gameState.characterID[0] = character;
                work->nameRaise          = 0;
                CharacterSelectMenu__SetNameAnimations(FALSE);
                PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
            }
            break;
        }
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r1, [r0, #0]
	mov r0, #1
	lsl r0, r0, #0x12
	mov r4, r2
	cmp r1, r0
	beq _02160092
	lsl r0, r0, #4
	cmp r1, r0
	beq _021600A0
	pop {r4, pc}
_02160092:
	mov r0, #1
	bl CharacterSelectMenu__Select
	mov r0, #1
	bl CharacterSelectMenu__SetNameAnimations
	pop {r4, pc}
_021600A0:
	ldr r0, =CharacterSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r2, =gameState
	ldr r1, [r2, #4]
	cmp r4, r1
	beq _021600C4
	ldr r1, =0x00000416
	str r4, [r2, #4]
	mov r2, #0
	strh r2, [r0, r1]
	mov r0, r2
	bl CharacterSelectMenu__SetNameAnimations
	mov r0, #2
	bl PlaySysMenuNavSfx
_021600C4:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void CharacterSelectMenu__SetNameAnimations(BOOL decided)
{
#ifdef NON_MATCHING
    CharacterSelectMenu *work = TaskGetWork(CharacterSelectMenu__Singleton, CharacterSelectMenu);

    if (gameState.characterID[0] != CHARACTER_BLAZE)
    {
        AnimatorSprite__SetAnimation(&work->aniName[CHARACTER_SONIC], decided ? TEXT_ANI_SONIC_DECIDED : TEXT_ANI_SONIC_CHOSEN);
        SetPaletteAnimation(&work->aniPalette[CHARACTER_SONIC], decided ? PALETTE_ANI_DECIDED : PALETTE_ANI_CHOSEN);
        AnimatorSprite__SetAnimation(&work->aniName[CHARACTER_BLAZE], TEXT_ANI_BLAZE);
        SetPaletteAnimation(&work->aniPalette[CHARACTER_BLAZE], PALETTE_ANI_IDLE);
    }
    else
    {
        AnimatorSprite__SetAnimation(&work->aniName[CHARACTER_BLAZE], decided ? TEXT_ANI_BLAZE_DECIDED : TEXT_ANI_BLAZE_CHOSEN);
        SetPaletteAnimation(&work->aniPalette[CHARACTER_BLAZE], decided ? PALETTE_ANI_DECIDED : PALETTE_ANI_CHOSEN);
        AnimatorSprite__SetAnimation(&work->aniName[CHARACTER_SONIC], TEXT_ANI_SONIC);
        SetPaletteAnimation(&work->aniPalette[CHARACTER_SONIC], PALETTE_ANI_IDLE);
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r4, r0
	ldr r0, =CharacterSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r5, r0
	ldr r0, =gameState
	ldr r0, [r0, #4]
	cmp r0, #1
	beq _02160126
	cmp r4, #0
	beq _021600F2
	mov r4, #2
	b _021600F4
_021600F2:
	mov r4, #1
_021600F4:
	mov r0, #0x45
	lsl r0, r0, #2
	add r0, r5, r0
	mov r1, r4
	bl AnimatorSprite__SetAnimation
	mov r0, #0x3b
	lsl r0, r0, #4
	add r0, r5, r0
	mov r1, r4
	bl SetPaletteAnimation
	mov r0, #0x5e
	lsl r0, r0, #2
	add r0, r5, r0
	mov r1, #3
	bl AnimatorSprite__SetAnimation
	mov r0, #0x3d
	lsl r0, r0, #4
	add r0, r5, r0
	mov r1, #0
	bl SetPaletteAnimation
	pop {r3, r4, r5, pc}
_02160126:
	cmp r4, #0
	beq _02160130
	mov r1, #5
	mov r4, #2
	b _02160134
_02160130:
	mov r1, #4
	mov r4, #1
_02160134:
	mov r0, #0x5e
	lsl r0, r0, #2
	add r0, r5, r0
	bl AnimatorSprite__SetAnimation
	mov r0, #0x3d
	lsl r0, r0, #4
	add r0, r5, r0
	mov r1, r4
	bl SetPaletteAnimation
	mov r0, #0x45
	lsl r0, r0, #2
	add r0, r5, r0
	mov r1, #0
	bl AnimatorSprite__SetAnimation
	mov r0, #0x3b
	lsl r0, r0, #4
	add r0, r5, r0
	mov r1, #0
	bl SetPaletteAnimation
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC Task *CharacterSelectMenuSlide__Create(void *value, s16 size, s16 start, s16 end, u16 delay, u16 duration, s16 curve, CharacterSelectMenuSlideCallback callback, Task *context)
{
#ifdef NON_MATCHING
    Task *task = TaskCreate(CharacterSelectMenuSlide__Main, CharacterSelectMenuSlide__Destructor, TASK_FLAG_NONE, 0, PRIORITY_SLIDE, TASK_GROUP(0), CharacterSelectMenuSlide);

    CharacterSelectMenuSlide *work = TaskGetWork(task, CharacterSelectMenuSlide);
    TaskInitWork16(work);

    work->value    = value;
    work->size     = size;
    work->start    = start;
    work->end      = end;
    work->delay    = delay;
    work->duration = duration;
    work->curve    = curve;
    work->callback = callback;
    work->context  = context;

    return task;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x14
	mov r5, r0
	ldr r0, =0x00003061
	str r3, [sp, #0xc]
	mov r7, r2
	str r0, [sp]
	mov r2, #0
	mov r6, r1
	str r2, [sp, #4]
	mov r0, #0x1c
	str r0, [sp, #8]
	ldr r0, =CharacterSelectMenuSlide__Main
	ldr r1, =CharacterSelectMenuSlide__Destructor
	mov r3, r2
	bl TaskCreate_
	str r0, [sp, #0x10]
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0
	mov r1, r4
	mov r2, #0x1c
	bl MIi_CpuClear16
	str r5, [r4]
	strh r6, [r4, #4]
	strh r7, [r4, #6]
	ldr r0, [sp, #0xc]
	strh r0, [r4, #8]
	add r0, sp, #0x18
	ldrh r1, [r0, #0x10]
	strh r1, [r4, #0xa]
	ldrh r1, [r0, #0x14]
	strh r1, [r4, #0xe]
	ldrh r0, [r0, #0x18]
	strh r0, [r4, #0x10]
	ldr r0, [sp, #0x34]
	str r0, [r4, #0x14]
	ldr r0, [sp, #0x38]
	str r0, [r4, #0x18]
	ldr r0, [sp, #0x10]
	add sp, #0x14
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void CharacterSelectMenuSlide__Destructor(Task *task)
{
#ifdef NON_MATCHING
    CharacterSelectMenuSlide *work = TaskGetWork(task, CharacterSelectMenuSlide);

    if (work->value != NULL)
    {
        if (work->size == sizeof(s16))
            *(s16 *)work->value = work->end;
        else if (work->size == sizeof(s32))
            *(s32 *)work->value = work->end;
    }

    if (work->callback != NULL)
        work->callback(work, work->context);
#else
    // clang-format off
	push {r3, lr}
	bl GetTaskWork_
	ldr r1, [r0, #0]
	cmp r1, #0
	beq _021601FA
	mov r2, #4
	ldrsh r2, [r0, r2]
	cmp r2, #2
	bne _021601F0
	mov r2, #8
	ldrsh r2, [r0, r2]
	strh r2, [r1]
	b _021601FA
_021601F0:
	cmp r2, #4
	bne _021601FA
	mov r2, #8
	ldrsh r2, [r0, r2]
	str r2, [r1]
_021601FA:
	ldr r2, [r0, #0x14]
	cmp r2, #0
	beq _02160204
	ldr r1, [r0, #0x18]
	blx r2
_02160204:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC BOOL CharacterSelectMenuSlide__IsSkipHeld(void)
{
#ifdef NON_MATCHING
    return (padInput.btnDown & (PAD_BUTTON_A | PAD_BUTTON_B)) != 0;
#else
    // clang-format off
	ldr r0, =padInput
	ldrh r1, [r0, #0]
	mov r0, #3
	tst r0, r1
	beq _02160216
	mov r0, #1
	bx lr
_02160216:
	mov r0, #0
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets the engine's backgrounds, and fades in from what the screen has.
NONMATCH_FUNC void CharacterSelectMenu__Main(void)
{
#ifdef NON_MATCHING
    CharacterSelectMenu *work = TaskGetWork(CharacterSelectMenu__Singleton, CharacterSelectMenu);

    if (work->useEngineB != GRAPHICS_ENGINE_B)
    {
        G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3000, GX_BG_CHARBASE_0x04000);

        renderCoreGFXControlA.bgPosition[BACKGROUND_0].x = renderCoreGFXControlA.bgPosition[BACKGROUND_0].y = 0;
        renderCoreGFXControlA.bgPosition[BACKGROUND_1].x = renderCoreGFXControlA.bgPosition[BACKGROUND_1].y = 0;
        renderCoreGFXControlA.bgPosition[BACKGROUND_2].x = renderCoreGFXControlA.bgPosition[BACKGROUND_2].y = 0;

        G2_SetBG0Priority(0);
        G2_SetBG1Priority(1);
        G2_SetBG2Priority(2);
        GX_SetVisiblePlane(GX_PLANEMASK_BG3);
    }
    else
    {
        G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3000, GX_BG_CHARBASE_0x04000);

        renderCoreGFXControlB.bgPosition[BACKGROUND_0].x = renderCoreGFXControlB.bgPosition[BACKGROUND_0].y = 0;
        renderCoreGFXControlB.bgPosition[BACKGROUND_1].x = renderCoreGFXControlB.bgPosition[BACKGROUND_1].y = 0;
        renderCoreGFXControlB.bgPosition[BACKGROUND_2].x = renderCoreGFXControlB.bgPosition[BACKGROUND_2].y = 0;

        G2S_SetBG0Priority(0);
        G2S_SetBG1Priority(1);
        G2S_SetBG2Priority(2);
        GXS_SetVisiblePlane(GX_PLANEMASK_BG3);
    }

    RenderCoreGFXControl *gfxControl, *otherControl;
    DrawFadeTaskFlags fadeFlags;
    if (work->useEngineB != GRAPHICS_ENGINE_B)
    {
        gfxControl   = &renderCoreGFXControlA;
        otherControl = &renderCoreGFXControlB;
        fadeFlags    = DRAW_FADE_TASK_FLAG_ENGINEA_ONLY;
    }
    else
    {
        gfxControl   = &renderCoreGFXControlB;
        otherControl = &renderCoreGFXControlA;
        fadeFlags    = DRAW_FADE_TASK_FLAG_ENGINEB_ONLY;
    }

    if (otherControl->brightness != RENDERCORE_BRIGHTNESS_DEFAULT)
        fadeFlags = DRAW_FADE_TASK_FLAG_NONE;

    if ((work->flags & CHARACTERSELECTMENU_FLAG_FADE_IN) != 0 && gfxControl->brightness != RENDERCORE_BRIGHTNESS_DEFAULT)
    {
        if (gfxControl->brightness < RENDERCORE_BRIGHTNESS_DEFAULT)
            fadeFlags |= DRAW_FADE_TASK_FLAG_FADE_TO_BLACK;
        else
            fadeFlags |= DRAW_FADE_TASK_FLAG_FADE_TO_BLACK | DRAW_FADE_TASK_FLAG_REVERSE_BRIGHTNESS;

        CreateDrawFadeTask(fadeFlags, FLOAT_TO_FX32(1.0));
    }
    else
    {
        gfxControl->brightness   = RENDERCORE_BRIGHTNESS_DEFAULT;
        otherControl->brightness = RENDERCORE_BRIGHTNESS_DEFAULT;
    }

    SetCurrentTaskMainEvent(CharacterSelectMenu__Main_InitGraphics);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	ldr r0, =CharacterSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r3, r0
	mov r0, #0xfd
	lsl r0, r0, #2
	ldr r0, [r3, r0]
	cmp r0, #1
	beq _02160288
	ldr r0, =0x0400000C
	mov r1, #0x43
	ldrh r2, [r0, #0]
	mov r4, #0
	and r2, r1
	ldr r1, =0x00008604
	orr r2, r1
	strh r2, [r0]
	ldr r2, =renderCoreGFXControlA
	strh r4, [r2, #0xa]
	ldrh r4, [r2, #0xa]
	strh r4, [r2, #8]
	strh r4, [r2, #6]
	strh r4, [r2, #4]
	strh r4, [r2, #2]
	strh r4, [r2]
	sub r2, r0, #4
	ldrh r5, [r2, #0]
	mov r4, #3
	bic r5, r4
	strh r5, [r2]
	sub r5, r0, #2
	ldrh r6, [r5, #0]
	mov r2, #1
	bic r6, r4
	orr r2, r6
	strh r2, [r5]
	ldrh r5, [r0, #0]
	mov r2, #2
	bic r5, r4
	mov r4, r5
	orr r4, r2
	strh r4, [r0]
	lsl r4, r1, #0x18
	ldr r1, [r4, #0]
	ldr r0, =0xFFFFE0FF
	and r1, r0
	lsl r0, r2, #0xa
	orr r0, r1
	str r0, [r4]
	b _021602D8
_02160288:
	ldr r0, =0x0400100C
	mov r1, #0x43
	ldrh r2, [r0, #0]
	and r2, r1
	ldr r1, =0x00008604
	orr r1, r2
	strh r1, [r0]
	ldr r1, =renderCoreGFXControlB
	mov r2, #0
	strh r2, [r1, #0xa]
	ldrh r2, [r1, #0xa]
	strh r2, [r1, #8]
	strh r2, [r1, #6]
	strh r2, [r1, #4]
	strh r2, [r1, #2]
	strh r2, [r1]
	sub r1, r0, #4
	ldrh r4, [r1, #0]
	mov r2, #3
	bic r4, r2
	strh r4, [r1]
	sub r4, r0, #2
	ldrh r5, [r4, #0]
	mov r1, #1
	bic r5, r2
	orr r1, r5
	strh r1, [r4]
	ldrh r4, [r0, #0]
	mov r1, #2
	bic r4, r2
	mov r2, r4
	orr r2, r1
	strh r2, [r0]
	sub r0, #0xc
	ldr r4, [r0, #0]
	ldr r2, =0xFFFFE0FF
	lsl r1, r1, #0xa
	and r2, r4
	orr r1, r2
	str r1, [r0]
_021602D8:
	mov r0, #0xfd
	lsl r0, r0, #2
	ldr r0, [r3, r0]
	cmp r0, #1
	beq _021602EA
	ldr r0, =renderCoreGFXControlA
	ldr r1, =renderCoreGFXControlB
	mov r2, #1
	b _021602F0
_021602EA:
	ldr r0, =renderCoreGFXControlB
	ldr r1, =renderCoreGFXControlA
	mov r2, #2
_021602F0:
	mov r4, #0x58
	ldrsh r4, [r1, r4]
	lsl r2, r2, #8
	cmp r4, #0
	beq _021602FC
	mov r2, #0
_021602FC:
	ldr r4, =0x00000414
	ldrh r4, [r3, r4]
	mov r3, #1
	tst r3, r4
	beq _02160326
	mov r3, #0x58
	ldrsh r3, [r0, r3]
	cmp r3, #0
	beq _02160326
	bge _02160314
	mov r0, #2
	b _02160316
_02160314:
	mov r0, #3
_02160316:
	orr r0, r2
	lsl r0, r0, #0x10
	mov r1, #1
	lsr r0, r0, #0x10
	lsl r1, r1, #0xc
	bl CreateDrawFadeTask
	b _02160330
_02160326:
	mov r2, #0
	add r0, #0x58
	strh r2, [r0]
	add r1, #0x58
	strh r2, [r1]
_02160330:
	ldr r0, =CharacterSelectMenu__Main_InitGraphics
	bl SetCurrentTaskMainEvent
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void CharacterSelectMenu__Main_InitGraphics(void)
{
#ifdef NON_MATCHING
    CharacterSelectMenu *work         = TaskGetWork(CharacterSelectMenu__Singleton, CharacterSelectMenu);
    CharacterSelectMenuAssets *assets = work->assets;
    void *file;

    work->timer = 0;

    TouchField__Init(&work->touchField);
    work->touchField.mode           = TOUCHFIELD_MODE_0;
    work->touchField.delayDuration1 = 0;
    work->touchField.rectSize2      = 0;

    // The background, out of the screen
    StageClear__LoadFiles(assets->archive, &file, ARCHIVE_FILE_BACKGROUND, NULL);
    VRAMSystem__GFXControl[work->useEngineB]->bgPosition[BACKGROUND_2].x = 0;
    VRAMSystem__GFXControl[work->useEngineB]->bgPosition[BACKGROUND_2].y = -HW_LCD_HEIGHT;
    InitBackground(&work->background, file, BACKGROUND_FLAG_LOAD_MAPPINGS, work->useEngineB, BACKGROUND_2, BG_DISPLAY_FULL_WIDTH, BG_DISPLAY_SINGLE_HEIGHT);
    DrawBackground(&work->background);
    work->background.flags &= ~BACKGROUND_FLAG_LOAD_MAPPINGS;
    work->background.flags |= BACKGROUND_FLAG_DISABLE_PALETTE | BACKGROUND_FLAG_DISABLE_PIXELS | BACKGROUND_FLAG_DISABLE_MAPPINGS;

    // Nothing in the 32 x 32 tiles below it
    BOOL useEngineB = work->useEngineB;
    s32 mappingsMode;
    u16 screenBaseA, screenBaseBlock;
    GetVRAMTileConfig(useEngineB, BACKGROUND_2, &mappingsMode, &screenBaseA, &screenBaseBlock);
    MI_CpuClear32((u8 *)VRAMSystem__VRAM_BG[useEngineB] + 0x10000 * screenBaseA + 0x800 * screenBaseBlock + sizeof(GXScrText32x32), sizeof(GXScrText32x32));

    // The title
    AnimatorSprite *aniTitle = &work->aniTitle;
    file                     = assets->sprText;
    SpriteUnknown__InitAnimator(aniTitle, file, TEXT_ANI_TITLE, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK, work->useEngineB,
                                SpriteUnknown__GetSpriteSizeFromAnim(file, work->useEngineB, TEXT_ANI_TITLE), PALETTE_ROW_1, SPRITE_PRIORITY_0, SPRITE_ORDER_0);
    aniTitle->pos.x = TITLE_X;
    aniTitle->pos.y = TITLE_HIDDEN_Y;
    AnimatorSprite__ProcessAnimationFast(aniTitle);

    AnimatorSprite *aniCursor = &work->aniCursor;
    file                      = assets->sprCursor;
    SpriteUnknown__InitAnimator(aniCursor, file, 1, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_DISABLE_LOOPING | ANIMATOR_FLAG_DISABLE_DRAW, work->useEngineB,
                                SpriteUnknown__GetSpriteSizeFromAnim(file, work->useEngineB, 1), PALETTE_ROW_2, SPRITE_PRIORITY_0, SPRITE_ORDER_0);
    AnimatorSprite__ProcessAnimationFast(aniCursor);

    StageClear__LoadFiles(assets->archive, &file, ARCHIVE_FILE_PORTRAITS, NULL);
    for (u32 i = 0; i < CHARACTER_SELECT_COUNT; i++)
    {
        AnimatorSprite *aniPortrait = &work->portrait[i].animator;
        u16 anim                    = i + 1;
        PaletteMode paletteMode     = work->useEngineB != GRAPHICS_ENGINE_B ? PALETTE_MODE_OBJ : PALETTE_MODE_SUB_OBJ;
        VRAMPixelKey vramPixels     = VRAMSystem__AllocSpriteVram(work->useEngineB, SpriteUnknown__GetSpriteSizeFromAnim(file, work->useEngineB, anim));

        AnimatorSprite__Init(aniPortrait, file, anim, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK, work->useEngineB, PIXEL_MODE_SPRITE, vramPixels, paletteMode, (VRAMPaletteKey)0,
                             SPRITE_PRIORITY_0, SPRITE_ORDER_31);
        aniPortrait->cParam.palette = i;
        aniPortrait->pos.x          = 0;
        aniPortrait->pos.y          = HW_LCD_HEIGHT;
        AnimatorSprite__ProcessAnimationFast(aniPortrait);

        Vec2Fx16 position;
        TouchRectUnknown rect; // only its box has a value
        position.x      = i == CHARACTER_BLAZE ? PORTRAIT_LEFT_X + PORTRAIT_SPACING : PORTRAIT_LEFT_X;
        position.y      = PORTRAIT_Y;
        rect.box.left   = 0;
        rect.box.top    = 0;
        rect.box.right  = PORTRAIT_WIDTH;
        rect.box.bottom = PORTRAIT_HEIGHT;
        TouchField__InitAreaShape(&work->portrait[i].touchArea, &position, TouchField__PointInRect, &rect, CharacterSelectMenu__TouchCallback_Character, (void *)i);
        TouchField__AddArea(&work->touchField, &work->portrait[i].touchArea, 0);
    }

    file = assets->sprText;
    for (u32 i = 0; i < CHARACTER_SELECT_COUNT; i++)
    {
        AnimatorSprite *aniName = &work->aniName[i];
        u16 anim                = i == CHARACTER_SONIC ? TEXT_ANI_SONIC : TEXT_ANI_BLAZE;

        SpriteUnknown__InitAnimator(aniName, file, anim, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_DISABLE_LOOPING, work->useEngineB,
                                    SpriteUnknown__GetSpriteSizeFromAnim(file, work->useEngineB, anim), PALETTE_ROW_3 + i, SPRITE_PRIORITY_0, SPRITE_ORDER_10);
        aniName->pos.x = TITLE_X;
        aniName->pos.y = TITLE_HIDDEN_Y;
        AnimatorSprite__ProcessAnimationFast(aniName);
    }

    CharacterSelectMenuButton *backButton = &work->backButton;
    file                                  = assets->sprBackButton;
    SpriteUnknown__InitAnimator(&backButton->animator, file, BACKBUTTON_ANI_IDLE, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_DISABLE_DRAW, work->useEngineB,
                                SpriteUnknown__GetSpriteSizeFromAnim(file, work->useEngineB, BACKBUTTON_ANI_IDLE), PALETTE_ROW_0, SPRITE_PRIORITY_0, SPRITE_ORDER_0);
    backButton->animator.pos.x = BACK_BUTTON_X;
    backButton->animator.pos.y = BACK_BUTTON_Y;
    TouchField__InitAreaSprite(&backButton->touchArea, &backButton->animator, 0, 0, CharacterSelectMenu__TouchCallback_BackButton, NULL);
    TouchField__AddArea(&work->touchField, &backButton->touchArea, 0);
    AnimatorSprite__ProcessAnimationFast(&backButton->animator);

    if ((work->flags & CHARACTERSELECTMENU_FLAG_NO_CANCEL) != 0)
        backButton->touchArea.responseFlags |= TOUCHAREA_RESPONSE_NO_BOUNDS_CHECK;

    for (u32 i = 0; i < CHARACTER_SELECT_COUNT; i++)
    {
        StageClear__LoadFiles(assets->archive, &file, ARCHIVE_FILE_PALETTES + i, NULL);
        InitPaletteAnimator(&work->aniPalette[i], file, PALETTE_ANI_IDLE, ANIMATORBPA_FLAG_CAN_LOOP, work->useEngineB != GRAPHICS_ENGINE_B ? PALETTE_MODE_OBJ : PALETTE_MODE_SUB_OBJ,
                            (VRAMPaletteKey)(i * PORTRAIT_PALETTE_SIZE));
        AnimatePalette(&work->aniPalette[i]);
    }

    work->nameRaise = 0;
    SetCurrentTaskMainEvent(CharacterSelectMenu__Main_Show);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x40
	ldr r0, =CharacterSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r0, [r4, #0]
	mov r1, #0
	str r0, [sp, #0x24]
	mov r0, #0x41
	lsl r0, r0, #4
	str r1, [r4, r0]
	sub r0, #0x18
	add r0, r4, r0
	bl TouchField__Init
	ldr r0, =0x00000404
	mov r3, #0
	str r3, [r4, r0]
	add r1, r0, #4
	strb r3, [r4, r1]
	add r0, r0, #6
	strb r3, [r4, r0]
	ldr r0, [sp, #0x24]
	add r1, sp, #0x3c
	ldr r0, [r0, #0]
	mov r2, #1
	bl StageClear__LoadFiles
	mov r3, #0xfd
	lsl r3, r3, #2
	ldr r0, [r4, r3]
	ldr r2, =VRAMSystem__GFXControl
	lsl r0, r0, #2
	ldr r0, [r2, r0]
	mov r1, #0
	strh r1, [r0, #8]
	ldr r0, [r4, r3]
	ldr r1, =0x0000FF40
	lsl r0, r0, #2
	ldr r0, [r2, r0]
	mov r2, #0x20
	strh r1, [r0, #0xa]
	mov r0, #2
	str r0, [sp]
	str r2, [sp, #4]
	mov r0, #0x18
	str r0, [sp, #8]
	ldr r1, [sp, #0x3c]
	ldr r3, [r4, r3]
	add r0, r4, #4
	bl InitBackground
	add r0, r4, #4
	bl DrawBackground
	ldr r1, [r4, #4]
	mov r0, #0x20
	bic r1, r0
	mov r0, #7
	orr r0, r1
	str r0, [r4, #4]
	mov r0, #0xfd
	lsl r0, r0, #2
	ldr r5, [r4, r0]
	add r0, sp, #0x28
	add r0, #2
	str r0, [sp]
	mov r0, r5
	mov r1, #2
	add r2, sp, #0x2c
	add r3, sp, #0x28
	bl GetVRAMTileConfig
	ldr r1, =VRAMSystem__VRAM_BG
	lsl r2, r5, #2
	ldr r1, [r1, r2]
	add r2, sp, #0x28
	ldrh r3, [r2, #0]
	ldrh r2, [r2, #2]
	mov r0, #0
	lsl r3, r3, #0x10
	lsl r2, r2, #0xb
	add r2, r3, r2
	add r1, r1, r2
	mov r2, #2
	lsl r2, r2, #0xa
	add r1, r1, r2
	bl MIi_CpuClear32
	ldr r0, [sp, #0x24]
	mov r1, #0xfd
	ldr r0, [r0, #0xc]
	mov r5, r4
	str r0, [sp, #0x3c]
	lsl r1, r1, #2
	ldr r1, [r4, r1]
	mov r2, #6
	add r5, #0x4c
	bl SpriteUnknown__GetSpriteSizeFromAnim
	mov r1, #0xfd
	lsl r1, r1, #2
	ldr r1, [r4, r1]
	mov r3, #1
	str r1, [sp]
	str r0, [sp, #4]
	str r3, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	ldr r1, [sp, #0x3c]
	mov r0, r5
	mov r2, #6
	lsl r3, r3, #0xb
	bl SpriteUnknown__InitAnimator
	mov r0, #0x80
	strh r0, [r5, #8]
	mov r0, #0xe0
	mov r1, #0
	strh r0, [r5, #0xa]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r0, [sp, #0x24]
	mov r1, #0xfd
	ldr r0, [r0, #8]
	mov r5, r4
	str r0, [sp, #0x3c]
	lsl r1, r1, #2
	ldr r1, [r4, r1]
	mov r2, #1
	add r5, #0xb0
	bl SpriteUnknown__GetSpriteSizeFromAnim
	mov r1, #0xfd
	lsl r1, r1, #2
	ldr r1, [r4, r1]
	ldr r3, =0x00000805
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #2
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	str r0, [sp, #0x10]
	ldr r1, [sp, #0x3c]
	mov r0, r5
	mov r2, #1
	bl SpriteUnknown__InitAnimator
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r0, [sp, #0x24]
	mov r2, #0
	ldr r0, [r0, #0]
	add r1, sp, #0x3c
	mov r3, r2
	bl StageClear__LoadFiles
	mov r0, #0x77
	lsl r0, r0, #2
	mov r6, #0
	add r7, r4, r0
_021604B0:
	add r0, r6, #1
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	str r0, [sp, #0x20]
	mov r0, #0xfd
	lsl r0, r0, #2
	mov r5, r7
	ldr r0, [r4, r0]
	add r5, #0x38
	cmp r0, #1
	beq _021604CC
	mov r0, #2
	str r0, [sp, #0x1c]
	b _021604D0
_021604CC:
	mov r0, #4
	str r0, [sp, #0x1c]
_021604D0:
	mov r1, #0xfd
	lsl r1, r1, #2
	ldr r0, [sp, #0x3c]
	ldr r1, [r4, r1]
	ldr r2, [sp, #0x20]
	bl SpriteUnknown__GetSpriteSizeFromAnim
	mov r1, r0
	mov r0, #0xfd
	lsl r0, r0, #2
	ldr r0, [r4, r0]
	bl VRAMSystem__AllocSpriteVram
	mov r1, #0xfd
	lsl r1, r1, #2
	ldr r1, [r4, r1]
	mov r3, #2
	str r1, [sp]
	mov r1, #0
	str r1, [sp, #4]
	str r0, [sp, #8]
	ldr r0, [sp, #0x1c]
	lsl r3, r3, #0xa
	str r0, [sp, #0xc]
	mov r0, r1
	str r0, [sp, #0x10]
	str r0, [sp, #0x14]
	mov r0, #0x1f
	str r0, [sp, #0x18]
	ldr r1, [sp, #0x3c]
	ldr r2, [sp, #0x20]
	mov r0, r5
	bl AnimatorSprite__Init
	mov r0, r5
	add r0, #0x50
	strh r6, [r0]
	mov r0, #0
	strh r0, [r5, #8]
	mov r0, #0xc0
	mov r1, #0
	strh r0, [r5, #0xa]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	cmp r6, #1
	beq _02160534
	mov r1, #0x30
	b _02160536
_02160534:
	mov r1, #0x88
_02160536:
	add r0, sp, #0x28
	strh r1, [r0, #0x10]
	mov r1, #0x38
	strh r1, [r0, #0x12]
	mov r1, #0
	add r0, sp, #0x28
	strh r1, [r0, #8]
	strh r1, [r0, #0xa]
	mov r1, #0x48
	strh r1, [r0, #0xc]
	mov r1, #0x70
	strh r1, [r0, #0xe]
	ldr r0, =CharacterSelectMenu__TouchCallback_Character
	ldr r2, =TouchField__PointInRect
	str r0, [sp]
	mov r0, r7
	add r1, sp, #0x38
	add r3, sp, #0x30
	str r6, [sp, #4]
	bl TouchField__InitAreaShape
	mov r0, #0xfe
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, r7
	mov r2, #0
	bl TouchField__AddArea
	add r6, r6, #1
	add r7, #0x9c
	cmp r6, #2
	blo _021604B0
	ldr r0, [sp, #0x24]
	mov r6, #0
	ldr r0, [r0, #0xc]
	str r0, [sp, #0x3c]
	mov r0, #0x45
	lsl r0, r0, #2
	add r5, r4, r0
_02160584:
	cmp r6, #0
	bne _0216058C
	mov r7, #0
	b _0216058E
_0216058C:
	mov r7, #3
_0216058E:
	mov r1, #0xfd
	lsl r1, r1, #2
	ldr r0, [sp, #0x3c]
	ldr r1, [r4, r1]
	mov r2, r7
	bl SpriteUnknown__GetSpriteSizeFromAnim
	mov r1, #0xfd
	lsl r1, r1, #2
	ldr r1, [r4, r1]
	ldr r3, =0x00000804
	str r1, [sp]
	str r0, [sp, #4]
	add r0, r6, #3
	lsl r0, r0, #0x18
	lsr r0, r0, #0x18
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	mov r0, #0xa
	str r0, [sp, #0x10]
	ldr r1, [sp, #0x3c]
	mov r0, r5
	mov r2, r7
	bl SpriteUnknown__InitAnimator
	mov r0, #0x80
	strh r0, [r5, #8]
	mov r0, #0xe0
	mov r1, #0
	strh r0, [r5, #0xa]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r6, r6, #1
	add r5, #0x64
	cmp r6, #2
	blo _02160584
	ldr r0, [sp, #0x24]
	mov r1, #0xc5
	ldr r0, [r0, #4]
	lsl r1, r1, #2
	add r6, r4, r1
	str r0, [sp, #0x3c]
	add r1, #0xe0
	mov r5, r6
	ldr r1, [r4, r1]
	mov r2, #0
	add r5, #0x38
	bl SpriteUnknown__GetSpriteSizeFromAnim
	mov r1, #0xfd
	lsl r1, r1, #2
	ldr r1, [r4, r1]
	mov r2, #0
	str r1, [sp]
	str r0, [sp, #4]
	str r2, [sp, #8]
	str r2, [sp, #0xc]
	str r2, [sp, #0x10]
	ldr r1, [sp, #0x3c]
	ldr r3, =0x00000801
	mov r0, r5
	bl SpriteUnknown__InitAnimator
	mov r0, #0x10
	strh r0, [r5, #8]
	mov r0, #0xb0
	strh r0, [r5, #0xa]
	ldr r0, =CharacterSelectMenu__TouchCallback_BackButton
	mov r2, #0
	str r0, [sp]
	mov r1, r6
	mov r0, r6
	add r1, #0x38
	mov r3, r2
	str r2, [sp, #4]
	bl TouchField__InitAreaSprite
	mov r0, #0xfe
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, r6
	mov r2, #0
	bl TouchField__AddArea
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r0, =0x00000414
	ldrh r1, [r4, r0]
	mov r0, #0x80
	tst r1, r0
	beq _02160656
	ldr r1, [r6, #0x14]
	orr r0, r1
	str r0, [r6, #0x14]
_02160656:
	mov r0, #0x3b
	mov r6, #0
	lsl r0, r0, #4
	add r5, r4, r0
	mov r7, r6
_02160660:
	ldr r0, [sp, #0x24]
	add r1, sp, #0x3c
	ldr r0, [r0, #0]
	add r2, r6, #2
	mov r3, #0
	bl StageClear__LoadFiles
	mov r0, #0xfd
	lsl r0, r0, #2
	ldr r0, [r4, r0]
	cmp r0, #1
	beq _0216067C
	mov r0, #2
	b _0216067E
_0216067C:
	mov r0, #4
_0216067E:
	str r0, [sp]
	str r7, [sp, #4]
	ldr r1, [sp, #0x3c]
	mov r0, r5
	mov r2, #0
	mov r3, #2
	bl InitPaletteAnimator
	mov r0, r5
	bl AnimatePalette
	mov r0, #2
	lsl r0, r0, #8
	add r6, r6, #1
	add r5, #0x20
	add r7, r7, r0
	cmp r6, #2
	blo _02160660
	ldr r0, =0x00000416
	mov r1, #0
	strh r1, [r4, r0]
	ldr r0, =CharacterSelectMenu__Main_Show
	bl SetCurrentTaskMainEvent
	add sp, #0x40
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void CharacterSelectMenu__Main_Show(void)
{
#ifdef NON_MATCHING
    CharacterSelectMenu *work = TaskGetWork(CharacterSelectMenu__Singleton, CharacterSelectMenu);

    if (work->useEngineB != GRAPHICS_ENGINE_B)
        GX_SetVisiblePlane(GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ);
    else
        GXS_SetVisiblePlane(GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ);

    TaskCreateNoWork(CharacterSelectMenu__Main_Draw, NULL, TASK_FLAG_NONE, 0, PRIORITY_DRAW, TASK_GROUP(0), CharacterSelectMenuDraw);
    CharacterSelectMenu__SlideIn(GetCurrentTask());
    SetCurrentTaskMainEvent(NULL);
#else
    // clang-format off
	push {lr}
	sub sp, #0xc
	ldr r0, =CharacterSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0xfd
	lsl r1, r1, #2
	ldr r0, [r0, r1]
	cmp r0, #1
	ldr r0, =0xFFFFE0FF
	beq _02160716
	mov r2, #1
	lsl r2, r2, #0x1a
	ldr r1, [r2, #0]
	and r1, r0
	mov r0, #7
	lsl r0, r0, #0xa
	orr r0, r1
	str r0, [r2]
	b _02160724
_02160716:
	ldr r2, =0x04001000
	ldr r1, [r2, #0]
	and r1, r0
	mov r0, #7
	lsl r0, r0, #0xa
	orr r0, r1
	str r0, [r2]
_02160724:
	ldr r0, =0x00003081
	mov r1, #0
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =CharacterSelectMenu__Main_Draw
	mov r2, r1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	bl GetCurrentTask
	bl CharacterSelectMenu__SlideIn
	mov r0, #0
	bl SetCurrentTaskMainEvent
	add sp, #0xc
	pop {pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void CharacterSelectMenu__Main_Open(void)
{
#ifdef NON_MATCHING
    CharacterSelectMenu *work = TaskGetWork(CharacterSelectMenu__Singleton, CharacterSelectMenu);

    if (work->assets->callback != NULL)
        work->assets->callback(CHARACTERSELECTMENU_EVENT_OPENED, 0, work->assets->context);

    TaskCreateNoWork(CharacterSelectMenu__Main_Animate, NULL, TASK_FLAG_NONE, 0, PRIORITY_ANIMATE, TASK_GROUP(0), CharacterSelectMenuAnimate);
    SetCurrentTaskMainEvent(CharacterSelectMenu__Main_Selecting);
    CharacterSelectMenu__Main_Selecting();
#else
    // clang-format off
	push {lr}
	sub sp, #0xc
	ldr r0, =CharacterSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r2, [r0, #0]
	ldr r3, [r2, #0x14]
	cmp r3, #0
	beq _0216077C
	ldr r2, [r2, #0x18]
	mov r0, #2
	mov r1, #0
	blx r3
_0216077C:
	ldr r0, =0x00003041
	mov r1, #0
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =CharacterSelectMenu__Main_Animate
	mov r2, r1
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	ldr r0, =CharacterSelectMenu__Main_Selecting
	bl SetCurrentTaskMainEvent
	bl CharacterSelectMenu__Main_Selecting
	add sp, #0xc
	pop {pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void CharacterSelectMenu__Main_Selecting(void)
{
#ifdef NON_MATCHING
    CharacterSelectMenu *work = TaskGetWork(CharacterSelectMenu__Singleton, CharacterSelectMenu);

    if (!TouchInput__IsTouchOn(&touchInput) && (padInput.btnPressRepeat & (PAD_KEY_LEFT | PAD_KEY_RIGHT)) != 0)
    {
        if (gameState.characterID[0] != CHARACTER_BLAZE)
            gameState.characterID[0] = CHARACTER_BLAZE;
        else
            gameState.characterID[0] = CHARACTER_SONIC;

        work->nameRaise = 0;
        CharacterSelectMenu__SetNameAnimations(FALSE);
        PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
    }

    if ((padInput.btnPress & PAD_BUTTON_A) != 0)
    {
        CharacterSelectMenu__SetNameAnimations(TRUE);
        CharacterSelectMenu__Select(CHARACTERSELECTMENU_SELECTION_DECIDED);
    }
    else if ((work->flags & CHARACTERSELECTMENU_FLAG_NO_CANCEL) == 0 && (padInput.btnPress & PAD_BUTTON_B) != 0)
    {
        CharacterSelectMenu__Select(CHARACTERSELECTMENU_SELECTION_CANCELLED);
    }
    else
    {
        TouchField__Process(&work->touchField);
    }
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =CharacterSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r4, r0
	ldr r0, =touchInput
	mov r1, #1
	ldrh r0, [r0, #0x12]
	tst r0, r1
	bne _021607F0
	ldr r0, =padInput
	ldrh r2, [r0, #8]
	mov r0, #0x30
	tst r0, r2
	beq _021607F0
	ldr r2, =gameState
	ldr r0, [r2, #4]
	cmp r0, #1
	beq _021607DC
	str r1, [r2, #4]
	b _021607E0
_021607DC:
	mov r0, #0
	str r0, [r2, #4]
_021607E0:
	ldr r1, =0x00000416
	mov r0, #0
	strh r0, [r4, r1]
	bl CharacterSelectMenu__SetNameAnimations
	mov r0, #2
	bl PlaySysMenuNavSfx
_021607F0:
	ldr r0, =padInput
	ldrh r1, [r0, #4]
	mov r0, #1
	mov r2, r1
	tst r2, r0
	beq _02160808
	bl CharacterSelectMenu__SetNameAnimations
	mov r0, #1
	bl CharacterSelectMenu__Select
	pop {r4, pc}
_02160808:
	ldr r0, =0x00000414
	ldrh r2, [r4, r0]
	mov r0, #0x80
	tst r0, r2
	bne _0216081E
	mov r0, #2
	tst r1, r0
	beq _0216081E
	bl CharacterSelectMenu__Select
	pop {r4, pc}
_0216081E:
	mov r0, #0xfe
	lsl r0, r0, #2
	add r0, r4, r0
	bl TouchField__Process
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void CharacterSelectMenu__Main_Animate(void)
{
#ifdef NON_MATCHING
    if (CharacterSelectMenu__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    CharacterSelectMenu *work = TaskGetWork(CharacterSelectMenu__Singleton, CharacterSelectMenu);

    AnimatorSprite__ProcessAnimationFast(&work->aniTitle);
    AnimatorSprite__ProcessAnimationFast(&work->aniCursor);

    for (u32 i = 0; i < CHARACTER_SELECT_COUNT; i++)
    {
        AnimatorSprite__ProcessAnimationFast(&work->portrait[i].animator);
        AnimatorSprite__ProcessAnimationFast(&work->aniName[i]);
    }

    AnimatorSprite__ProcessAnimationFast(&work->backButton.animator);

    for (u32 i = 0; i < CHARACTER_SELECT_COUNT; i++)
    {
        AnimatePalette(&work->aniPalette[i]);
    }

    work->nameRaise += work->nameRaiseSpeed;
    if (work->nameRaise > NAME_RAISE_MAX)
        work->nameRaise = NAME_RAISE_MAX;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	ldr r0, =CharacterSelectMenu__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _02160854
	bl DestroyCurrentTask
	pop {r3, r4, r5, r6, r7, pc}
_02160854:
	bl GetTaskWork_
	mov r1, #0
	mov r7, r0
	add r0, #0x4c
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, r7
	mov r1, #0
	add r0, #0xb0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0x77
	lsl r0, r0, #2
	add r4, r7, r0
	sub r0, #0xc8
	mov r6, #0
	add r5, r7, r0
_0216087C:
	mov r0, r4
	mov r1, #0
	add r0, #0x38
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r6, r6, #1
	add r4, #0x9c
	add r5, #0x64
	cmp r6, #2
	blo _0216087C
	mov r0, #0xd3
	lsl r0, r0, #2
	mov r1, #0
	add r0, r7, r0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0x3b
	lsl r0, r0, #4
	mov r5, #0
	add r4, r7, r0
_021608B2:
	mov r0, r4
	bl AnimatePalette
	add r5, r5, #1
	add r4, #0x20
	cmp r5, #2
	blo _021608B2
	ldr r1, =0x00000416
	add r0, r1, #2
	ldrsh r2, [r7, r1]
	ldrsh r0, [r7, r0]
	add r0, r2, r0
	strh r0, [r7, r1]
	mov r0, #3
	ldrsh r2, [r7, r1]
	lsl r0, r0, #0xc
	cmp r2, r0
	ble _021608D8
	strh r0, [r7, r1]
_021608D8:
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void CharacterSelectMenu__Main_Draw(void)
{
#ifdef NON_MATCHING
    if (CharacterSelectMenu__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    CharacterSelectMenu *work = TaskGetWork(CharacterSelectMenu__Singleton, CharacterSelectMenu);

    AnimatorSprite__DrawFrame(&work->aniTitle);

    work->aniCursor.pos.x = PORTRAIT_LEFT_X + PORTRAIT_SPACING * gameState.characterID[0];
    work->aniCursor.pos.y = CURSOR_Y;
    AnimatorSprite__DrawFrame(&work->aniCursor);

    for (u32 i = 0; i < CHARACTER_SELECT_COUNT; i++)
    {
        AnimatorSprite *aniPortrait = &work->portrait[i].animator;
        AnimatorSprite *aniName     = &work->aniName[i];

        AnimatorSprite__DrawFrame(aniPortrait);

        u16 raise = 0;
        if (i == gameState.characterID[0])
            raise = FX32_TO_WHOLE(work->nameRaise);

        aniName->pos.x = aniPortrait->pos.x - raise + NAME_X + PORTRAIT_SPACING * i;
        aniName->pos.y = aniPortrait->pos.y - raise + NAME_Y;
        AnimatorSprite__DrawFrame(aniName);
    }

    AnimatorSprite__DrawFrame(&work->backButton.animator);

    for (u32 i = 0; i < CHARACTER_SELECT_COUNT; i++)
    {
        DrawAnimatedPalette(&work->aniPalette[i]);
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #8
	ldr r0, =CharacterSelectMenu__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _021608F8
	bl DestroyCurrentTask
	add sp, #8
	pop {r3, r4, r5, r6, r7, pc}
_021608F8:
	bl GetTaskWork_
	str r0, [sp, #4]
	add r0, #0x4c
	bl AnimatorSprite__DrawFrame
	ldr r1, =gameState
	ldr r0, [sp, #4]
	ldr r2, [r1, #4]
	mov r1, #0x58
	mul r1, r2
	add r0, #0xb0
	add r1, #0x30
	strh r1, [r0, #8]
	mov r1, #0xa1
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	mov r1, #0x77
	mov r6, #0
	ldr r0, [sp, #4]
	lsl r1, r1, #2
	add r0, r0, r1
	str r0, [sp]
	ldr r0, [sp, #4]
	sub r1, #0xc8
	add r4, r0, r1
	mov r7, r6
_02160930:
	ldr r5, [sp]
	add r5, #0x38
	mov r0, r5
	bl AnimatorSprite__DrawFrame
	ldr r0, =gameState
	ldr r0, [r0, #4]
	cmp r6, r0
	bne _0216094E
	ldr r1, [sp, #4]
	ldr r0, =0x00000416
	ldrsh r0, [r1, r0]
	lsl r0, r0, #4
	lsr r0, r0, #0x10
	b _02160950
_0216094E:
	mov r0, #0
_02160950:
	mov r1, #8
	ldrsh r1, [r5, r1]
	sub r1, r1, r0
	add r1, #0x2c
	add r1, r1, r7
	strh r1, [r4, #8]
	mov r1, #0xa
	ldrsh r1, [r5, r1]
	sub r0, r1, r0
	add r0, #0x98
	strh r0, [r4, #0xa]
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	ldr r0, [sp]
	add r6, r6, #1
	add r0, #0x9c
	str r0, [sp]
	add r4, #0x64
	add r7, #0x58
	cmp r6, #2
	blo _02160930
	mov r1, #0xd3
	ldr r0, [sp, #4]
	lsl r1, r1, #2
	add r0, r0, r1
	bl AnimatorSprite__DrawFrame
	mov r1, #0x3b
	ldr r0, [sp, #4]
	lsl r1, r1, #4
	mov r4, #0
	add r5, r0, r1
_02160992:
	mov r0, r5
	bl DrawAnimatedPalette
	add r4, r4, #1
	add r5, #0x20
	cmp r4, #2
	blo _02160992
	add sp, #8
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void CharacterSelectMenu__Main_ShowSelection(void)
{
#ifdef NON_MATCHING
    CharacterSelectMenu *work = TaskGetWork(CharacterSelectMenu__Singleton, CharacterSelectMenu);

    if (work->timer > SHOW_SELECTION_TIME)
        CharacterSelectMenu__StartExit();
    else
        work->timer++;
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =CharacterSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x41
	lsl r1, r1, #4
	ldr r2, [r0, r1]
	cmp r2, #0x20
	ble _021609CA
	bl CharacterSelectMenu__StartExit
	pop {r3, pc}
_021609CA:
	add r2, r2, #1
	str r2, [r0, r1]
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void CharacterSelectMenu__Main_StartFade(void)
{
#ifdef NON_MATCHING
    TaskGetWork(CharacterSelectMenu__Singleton, CharacterSelectMenu);

    SetCurrentTaskMainEvent(CharacterSelectMenu__Main_WaitFade);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =CharacterSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	ldr r0, =CharacterSelectMenu__Main_WaitFade
	bl SetCurrentTaskMainEvent
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void CharacterSelectMenu__Main_WaitFade(void)
{
#ifdef NON_MATCHING
    if (IsDrawFadeTaskFinished())
    {
        CharacterSelectMenu *work = TaskGetWork(CharacterSelectMenu__Singleton, CharacterSelectMenu);

        work->assets->selection = work->selection;
        DestroyDrawFadeTask();
        DestroyCurrentTask();
    }
#else
    // clang-format off
	push {r3, lr}
	bl IsDrawFadeTaskFinished
	cmp r0, #0
	beq _02160A14
	ldr r0, =CharacterSelectMenu__Singleton
	ldr r0, [r0, #0]
	bl GetTaskWork_
	mov r1, #0x3f
	lsl r1, r1, #4
	ldr r1, [r0, r1]
	ldr r0, [r0, #0]
	str r1, [r0, #0x10]
	bl DestroyDrawFadeTask
	bl DestroyCurrentTask
_02160A14:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void CharacterSelectMenuSlide__Main(void)
{
#ifdef NON_MATCHING
    if (CharacterSelectMenu__Singleton == NULL)
    {
        DestroyCurrentTask();
        return;
    }

    CharacterSelectMenuSlide *work = TaskGetWorkCurrent(CharacterSelectMenuSlide);

    if (work->timer >= work->duration)
    {
        DestroyCurrentTask();
        return;
    }

    fx32 value = InterpolateEased(work->start, work->end, work->duration, work->timer, work->curve);
    if (work->size == sizeof(s16))
        *(s16 *)work->value = value;
    else if (work->size == sizeof(s32))
        *(s32 *)work->value = value;

    if (work->delay != 0)
        work->delay--;
    else
        work->timer++;

    CharacterSelectMenuSlide__IsSkipHeld(); // it asks, and does nothing with the answer
#else
    // clang-format off
	push {r3, r4, lr}
	sub sp, #4
	ldr r0, =CharacterSelectMenu__Singleton
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _02160A30
	bl DestroyCurrentTask
	add sp, #4
	pop {r3, r4, pc}
_02160A30:
	bl GetCurrentTaskWork_
	mov r4, r0
	ldrh r3, [r4, #0xc]
	ldrh r2, [r4, #0xe]
	cmp r2, r3
	bhi _02160A46
	bl DestroyCurrentTask
	add sp, #4
	pop {r3, r4, pc}
_02160A46:
	mov r0, #0x10
	ldrsh r0, [r4, r0]
	mov r1, #8
	str r0, [sp]
	mov r0, #6
	ldrsh r0, [r4, r0]
	ldrsh r1, [r4, r1]
	bl InterpolateEased
	mov r1, #4
	ldrsh r1, [r4, r1]
	cmp r1, #2
	bne _02160A66
	ldr r1, [r4, #0]
	strh r0, [r1]
	b _02160A6E
_02160A66:
	cmp r1, #4
	bne _02160A6E
	ldr r1, [r4, #0]
	str r0, [r1]
_02160A6E:
	ldrh r0, [r4, #0xa]
	cmp r0, #0
	beq _02160A7A
	sub r0, r0, #1
	strh r0, [r4, #0xa]
	b _02160A80
_02160A7A:
	ldrh r0, [r4, #0xc]
	add r0, r0, #1
	strh r0, [r4, #0xc]
_02160A80:
	bl CharacterSelectMenuSlide__IsSkipHeld
	add sp, #4
	pop {r3, r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>
