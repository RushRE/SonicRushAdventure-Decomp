#include <menu/vsCharacterSelectMenu.h>
#include <menu/vsLobbyMenu.h>
#include <menu/stageClear.h>
#include <game/audio/sysSound.h>
#include <game/file/archiveFile.h>
#include <game/graphics/renderCore.h>
#include <game/graphics/sprite.h>
#include <game/graphics/spriteUnknown.h>
#include <game/input/padInput.h>
#include <game/input/touchField.h>
#include <game/system/allocator.h>
#include <game/system/task.h>
#include <game/text/fontWindowFrame.h>

// --------------------
// CONSTANTS
// --------------------

#define SPRITE_COUNT     8
#define TOUCH_AREA_COUNT 2
#define TASK_COUNT       3

#define PRIORITY_MAIN    (TASK_PRIORITY_UPDATE_LIST_START + 0x3041)
#define PRIORITY_ANIMATE (TASK_PRIORITY_UPDATE_LIST_START + 0x3021)
#define PRIORITY_DRAW    (TASK_PRIORITY_UPDATE_LIST_START + 0x3081)

#define SCALE_ONE  FLOAT_TO_FX32(1.0)
#define ARROW_STEP FLOAT_TO_FX32(0.5)
#define ARROW_END  FLOAT_TO_FX32(2.0)

#define OPEN_TIME        12 // frames the window takes to open and to close
#define SHOW_CHOICE_TIME 32 // frames the chosen character is shown

#define WINDOW_X        3 // tiles
#define WINDOW_Y        4
#define WINDOW_WIDTH    26
#define WINDOW_HEIGHT   17
#define WINDOW_PRIORITY 1
#define WINDOW_ORDER    31
#define WINDOW_PALETTE  9
#define WINDOW_PIVOT_X  0x68
#define WINDOW_PIVOT_Y  0x44

#define CURSOR_OFFSET_X 4 // of the pointer from its character's sprite
#define CURSOR_OFFSET_Y 8

#define SYS_SFX_TAKEN 4

#define LOBBY_MESSAGE_CHOOSE_CHARACTER 5

// --------------------
// ENUMS
// --------------------

enum VSCharacterSelectDrawFlags_
{
    DRAW_FLAG_ANIMATE = 1 << 0,
    DRAW_FLAG_WINDOW  = 1 << 1,
    DRAW_FLAG_SPRITES = 1 << 2,
};

// Sprites, as in VSLobbyMenu__CharacterSelectSprites
enum VSCharacterSelectSprite_
{
    SPRITE_OTHER_SONIC_INFO, // these two are only read for the places of the other player's mark
    SPRITE_OTHER_BLAZE_INFO,
    SPRITE_OTHER_MARK,
    SPRITE_OWN_MARK,
    SPRITE_SONIC,
    SPRITE_BLAZE,
    SPRITE_UNKNOWN_6,
    SPRITE_CURSOR,
};

enum VSCharacterSelectSelection_
{
    SELECTION_SONIC = 2,
    SELECTION_BLAZE,
    SELECTION_SONIC_GIVEN, // the other console agreed
    SELECTION_BLAZE_GIVEN,
};

// --------------------
// STRUCTS
// --------------------

typedef struct VSCharacterSelectState_
{
    VSCharacterSelectStatus status;
    u32 cursor; // VSCharacterSelectSelection
    u32 other;  // the other player's, when it has one
    fx16 bounce;
    BOOL timeUp;
} VSCharacterSelectMenuState;

typedef struct VSCharacterSelectAssets_
{
    void *archive;
    void *sprMenu;
    void *sprText;
} VSCharacterSelectMenuAssets;

typedef struct VSCharacterSelectSprites_
{
    AnimatorSprite animators[SPRITE_COUNT];
    TouchArea touchAreas[TOUCH_AREA_COUNT];
} VSCharacterSelectSprites;

typedef struct VSCharacterSelectWindow_
{
    FontWindowFrame frame;
    s16 scaleX;
    s16 scaleY;
} VSCharacterSelectWindow;

struct VSCharacterSelect_;
typedef void (*VSCharacterSelectStateFunc)(struct VSCharacterSelect_ *work);

typedef struct VSCharacterSelect_
{
    Task *tasks[TASK_COUNT];
    VSCharacterSelectStateFunc state;
    u32 timer;
    u16 flags;
    BOOL cancelled;
    VSCharacterSelectMenuState menu;
    VSCharacterSelectMenuAssets assets;
    VSCharacterSelectSprites sprites;
    VSCharacterSelectWindow window;
} VSCharacterSelect;

// --------------------
// VARIABLES
// --------------------

static const char aDmcsVsItaBac[] = "/dmcs_vs_ita.bac";
static const char aDmcsVsFraBac[] = "/dmcs_vs_fra.bac";
static const char aDmcsVsJpnBac[] = "/dmcs_vs_jpn.bac";
static const char aDmcsVsSpaBac[] = "/dmcs_vs_spa.bac";
static const char aDmcsVsEngBac[] = "/dmcs_vs_eng.bac";
static const char aDmcsVsDeuBac[] = "/dmcs_vs_deu.bac";
static const char aDmwlStateItaBa[] = "/dmwl_state_ita.bac";
static const char aDmwlStateSpaBa[] = "/dmwl_state_spa.bac";
static const char aDmvsTitleItaBa_0[] = "/dmvs_title_ita.bac";
static const char aDmvsTitleSpaBa_0[] = "/dmvs_title_spa.bac";
static const char aDmvsTitleJpnBa_0[] = "/dmvs_title_jpn.bac";
static const char aDmvsTitleEngBa_0[] = "/dmvs_title_eng.bac";
static const char aDmwlStateJpnBa[] = "/dmwl_state_jpn.bac";
static const char aDmwlStateEngBa[] = "/dmwl_state_eng.bac";
static const char aDmvsTitleFraBa_0[] = "/dmvs_title_fra.bac";
static const char aDmwlStateFraBa[] = "/dmwl_state_fra.bac";
static const char aDmwlStateDeuBa[] = "/dmwl_state_deu.bac";
static const char aDmvsTitleDeuBa_0[] = "/dmvs_title_deu.bac";

// by OSLanguage; VSState reads it
const char *VSState__StateSpriteFiles[] = {
    aDmwlStateJpnBa, aDmwlStateEngBa, aDmwlStateFraBa, aDmwlStateDeuBa, aDmwlStateItaBa, aDmwlStateSpaBa,
};

// by OSLanguage
static const char *VSCharacterSelect__TextSpriteFiles[] = {
    aDmcsVsJpnBac, aDmcsVsEngBac, aDmcsVsFraBac, aDmcsVsDeuBac, aDmcsVsItaBac, aDmcsVsSpaBac,
};

// by OSLanguage; the lobby reads it
const char *VSLobbyMenu__TitleSpriteFiles[] = {
    aDmvsTitleJpnBa_0, aDmvsTitleEngBa_0, aDmvsTitleFraBa_0, aDmvsTitleDeuBa_0, aDmvsTitleItaBa_0, aDmvsTitleSpaBa_0,
};

static const char aNarcDmcsVsNarc[] = "/narc/dmcs_vs.narc";
static const char aDmcsVsBac[]      = "/dmcs_vs.bac";

// --------------------
// FUNCTION DECLS
// --------------------

static void VSCharacterSelect__SetState(VSCharacterSelect *work, VSCharacterSelectStateFunc state);
static void VSCharacterSelect__Init(VSCharacterSelect *work);
static void VSCharacterSelect__Release(VSCharacterSelect *work);
static void VSCharacterSelectState__Init(VSCharacterSelectMenuState *menu);
static void VSCharacterSelectState__Release(VSCharacterSelectMenuState *menu);
static void VSCharacterSelect__LoadAssets(VSCharacterSelectMenuAssets *assets);
static void VSCharacterSelect__ReleaseAssets(VSCharacterSelectMenuAssets *assets);
static void VSCharacterSelect__InitSprites(VSCharacterSelectSprites *sprites, VSCharacterSelectMenuAssets *assets);
static void VSCharacterSelect__ReleaseSprites(VSCharacterSelectSprites *sprites);
static void VSCharacterSelect__InitWindow(VSCharacterSelectWindow *window);
static void VSCharacterSelect__ReleaseWindow(VSCharacterSelectWindow *window);
static void VSCharacterSelect__Animate(VSCharacterSelect *work);
static void VSCharacterSelect__Draw(VSCharacterSelect *work);
static void VSCharacterSelect__State_Init(VSCharacterSelect *work);
static void VSCharacterSelect__State_Open(VSCharacterSelect *work);
static void VSCharacterSelect__State_Choose(VSCharacterSelect *work);
static void VSCharacterSelect__State_AwaitAnswer(VSCharacterSelect *work);
static void VSCharacterSelect__State_ShowChoice(VSCharacterSelect *work);
static void VSCharacterSelect__State_Close(VSCharacterSelect *work);
static void VSCharacterSelect__State_Closed(VSCharacterSelect *work);
static void VSCharacterSelect__State_TimeUp(VSCharacterSelect *work);
static void VSCharacterSelect__State_TimeUpAwait(VSCharacterSelect *work);
static void VSCharacterSelect__State_TimeUpRetry(VSCharacterSelect *work);
static void VSCharacterSelect__Main1(void);
static void VSCharacterSelect__Main2(void);
static void VSCharacterSelect__Main3(void);

// --------------------
// FUNCTIONS
// --------------------

#include <nitro/code16.h>
// Makes the screen's work, without showing it.
NONMATCH_FUNC void VSCharacterSelect__Alloc(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu__sVars.characterSelect = HeapAllocHead(HEAP_SYSTEM, sizeof(VSCharacterSelect));
    VSCharacterSelect__Init(VSLobbyMenu__sVars.characterSelect);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =0x00000408
	bl _AllocHeadHEAP_SYSTEM
	ldr r1, =VSLobbyMenu__sVars
	str r0, [r1, #4]
	bl VSCharacterSelect__Init
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Frees what VSCharacterSelect__Alloc made.
NONMATCH_FUNC void VSCharacterSelect__Free(void)
{
#ifdef NON_MATCHING
    VSCharacterSelect__Release(VSLobbyMenu__sVars.characterSelect);
    HeapFree(HEAP_SYSTEM, VSLobbyMenu__sVars.characterSelect);
    VSLobbyMenu__sVars.characterSelect = NULL;
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =VSLobbyMenu__sVars
	ldr r0, [r0, #4]
	bl VSCharacterSelect__Release
	ldr r0, =VSLobbyMenu__sVars
	ldr r0, [r0, #4]
	bl _FreeHEAP_SYSTEM
	ldr r0, =VSLobbyMenu__sVars
	mov r1, #0
	str r1, [r0, #4]
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Shows the screen.
NONMATCH_FUNC void VSCharacterSelect__Create(void)
{
#ifdef NON_MATCHING
    VSCharacterSelect *work = VSLobbyMenu__sVars.characterSelect;

    if (work->cancelled)
    {
        work->menu.status = VSCHARACTERSELECT_STATUS_ABORTED;
        return;
    }

    work->tasks[0] = TaskCreateNoWork(VSCharacterSelect__Main1, NULL, TASK_FLAG_NONE, 0, PRIORITY_MAIN, TASK_GROUP(0), "VSCharacterSelect1");
    work->tasks[1] = TaskCreateNoWork(VSCharacterSelect__Main2, NULL, TASK_FLAG_NONE, 0, PRIORITY_ANIMATE, TASK_GROUP(0), "VSCharacterSelect2");
    work->tasks[2] = TaskCreateNoWork(VSCharacterSelect__Main3, NULL, TASK_FLAG_NONE, 0, PRIORITY_DRAW, TASK_GROUP(0), "VSCharacterSelect3");
    VSCharacterSelect__SetState(work, VSCharacterSelect__State_Init);
    work->menu.status = VSCHARACTERSELECT_STATUS_ACTIVE;
#else
    // clang-format off
	push {r4, r5, lr}
	sub sp, #0xc
	ldr r0, =VSLobbyMenu__sVars
	ldr r5, [r0, #4]
	ldr r0, [r5, #0x18]
	mov r4, r5
	add r4, #0x1c
	cmp r0, #0
	beq _021622F2
	mov r0, #4
	add sp, #0xc
	str r0, [r4]
	pop {r4, r5, pc}
_021622F2:
	ldr r0, =0x00003041
	mov r1, #0
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSCharacterSelect__Main1
	str r1, [sp, #8]
	mov r2, r1
	mov r3, r1
	bl TaskCreate_
	mov r1, #0
	str r0, [r5]
	ldr r0, =0x00003021
	mov r2, r1
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSCharacterSelect__Main2
	str r1, [sp, #8]
	mov r3, r1
	bl TaskCreate_
	mov r1, #0
	str r0, [r5, #4]
	ldr r0, =0x00003081
	mov r2, r1
	str r0, [sp]
	str r1, [sp, #4]
	ldr r0, =VSCharacterSelect__Main3
	mov r3, r1
	str r1, [sp, #8]
	bl TaskCreate_
	str r0, [r5, #8]
	ldr r1, =VSCharacterSelect__State_Init
	mov r0, r5
	bl VSCharacterSelect__SetState
	mov r0, #1
	str r0, [r4]
	add sp, #0xc
	pop {r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Asks the screen to close, when the match is called off.
NONMATCH_FUNC void VSCharacterSelect__Abort(void)
{
#ifdef NON_MATCHING
    VSLobbyMenu__sVars.characterSelect->cancelled = TRUE;
#else
    // clang-format off
	ldr r0, =VSLobbyMenu__sVars
	mov r1, #1
	ldr r0, [r0, #4]
	str r1, [r0, #0x18]
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The screen has closed.
NONMATCH_FUNC BOOL VSCharacterSelect__IsFinished(void)
{
#ifdef NON_MATCHING
    return VSLobbyMenu__sVars.characterSelect->menu.status != VSCHARACTERSELECT_STATUS_ACTIVE;
#else
    // clang-format off
	ldr r0, =VSLobbyMenu__sVars
	ldr r0, [r0, #4]
	ldr r0, [r0, #0x1c]
	cmp r0, #1
	bne _02162382
	mov r0, #0
	bx lr
_02162382:
	mov r0, #1
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The next thing the screen does, each frame.
NONMATCH_FUNC void VSCharacterSelect__SetState(VSCharacterSelect *work, VSCharacterSelectStateFunc state)
{
#ifdef NON_MATCHING
    work->state = state;
    work->timer = 0;
#else
    // clang-format off
	str r1, [r0, #0xc]
	mov r1, #0
	str r1, [r0, #0x10]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up the work and loads its files.
NONMATCH_FUNC void VSCharacterSelect__Init(VSCharacterSelect *work)
{
#ifdef NON_MATCHING
    MI_CpuClear16(work, sizeof(VSCharacterSelect));
    VSCharacterSelectState__Init(&work->menu);
    VSCharacterSelect__LoadAssets(&work->assets);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r2, =0x00000408
	mov r0, #0
	mov r1, r4
	bl MIi_CpuClear16
	mov r0, r4
	add r0, #0x1c
	bl VSCharacterSelectState__Init
	add r4, #0x30
	mov r0, r4
	bl VSCharacterSelect__LoadAssets
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Undoes VSCharacterSelect__Init.
NONMATCH_FUNC void VSCharacterSelect__Release(VSCharacterSelect *work)
{
#ifdef NON_MATCHING
    VSCharacterSelect__ReleaseAssets(&work->assets);
    VSCharacterSelectState__Release(&work->menu);
    MI_CpuClear16(work, sizeof(VSCharacterSelect));
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	add r0, #0x30
	bl VSCharacterSelect__ReleaseAssets
	mov r0, r4
	add r0, #0x1c
	bl VSCharacterSelectState__Release
	ldr r2, =0x00000408
	mov r0, #0
	mov r1, r4
	bl MIi_CpuClear16
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The state of the choice, before the screen is shown.
NONMATCH_FUNC void VSCharacterSelectState__Init(VSCharacterSelectMenuState *menu)
{
#ifdef NON_MATCHING
    menu->status = VSCHARACTERSELECT_STATUS_NONE;
    menu->cursor = SELECTION_SONIC;
    menu->other  = SELECTION_SONIC;
    menu->bounce = 0;
#else
    // clang-format off
	mov r2, #0
	str r2, [r0]
	mov r1, #2
	str r1, [r0, #4]
	str r1, [r0, #8]
	strh r2, [r0, #0xc]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The state of the choice, once the work is freed.
NONMATCH_FUNC void VSCharacterSelectState__Release(VSCharacterSelectMenuState *menu)
{
#ifdef NON_MATCHING
    menu->status = VSCHARACTERSELECT_STATUS_CLOSED;
#else
    // clang-format off
	mov r1, #2
	str r1, [r0]
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Loads the screen's sprites, with the text of the console's language.
NONMATCH_FUNC void VSCharacterSelect__LoadAssets(VSCharacterSelectMenuAssets *assets)
{
#ifdef NON_MATCHING
    u32 language;

    assets->archive = ArchiveFile__Load(aNarcDmcsVsNarc, ARCHIVEFILE_ID_NONE, ARCHIVEFILE_AUTO_ALLOC_TAIL_USER, ARCHIVEFILE_FLAG_NONE, NULL);

    switch (*RenderCore_GetLanguagePtr())
    {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
            language = *RenderCore_GetLanguagePtr();
            break;

        default:
            language = 1;
            break;
    }

    StageClear__LoadFiles(assets->archive, &assets->sprMenu, aDmcsVsBac, &assets->sprText, VSCharacterSelect__TextSpriteFiles[language], NULL);
#else
    // clang-format off
	push {r4, lr}
	sub sp, #8
	mov r3, #0
	mov r4, r0
	sub r1, r3, #1
	ldr r0, =aNarcDmcsVsNarc
	str r3, [sp]
	mov r2, r1
	bl ArchiveFile__Load
	str r0, [r4]
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	cmp r0, #5
	bhi _02162434
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02162420:
	.hword _0216242C - _02162420 - 2
	.hword _0216242C - _02162420 - 2
	.hword _0216242C - _02162420 - 2
	.hword _0216242C - _02162420 - 2
	.hword _0216242C - _02162420 - 2
	.hword _0216242C - _02162420 - 2
_0216242C:
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	b _02162436
_02162434:
	mov r0, #1
_02162436:
	lsl r1, r0, #2
	ldr r0, =0x0217EC04
	ldr r2, =aDmcsVsBac
	ldr r0, [r0, r1]
	add r1, r4, #4
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #4]
	ldr r0, [r4, #0]
	add r4, #8
	mov r3, r4
	bl StageClear__LoadFiles
	add sp, #8
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Frees the screen's files.
NONMATCH_FUNC void VSCharacterSelect__ReleaseAssets(VSCharacterSelectMenuAssets *assets)
{
#ifdef NON_MATCHING
    HeapFree(HEAP_USER, assets->archive);
    MI_CpuClear32(assets, sizeof(VSCharacterSelectMenuAssets));
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0]
	bl _FreeHEAP_USER
	mov r0, #0
	mov r1, r4
	mov r2, #0xc
	bl MIi_CpuClear32
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up the sprites on the bottom screen and the two areas that are touched.
NONMATCH_FUNC void VSCharacterSelect__InitSprites(VSCharacterSelectSprites *sprites, VSCharacterSelectMenuAssets *assets)
{
#ifdef NON_MATCHING
    AnimatorSprite *animator;
    const VSLobbySpriteInfo *info;
    TouchField *touchField;
    void *file;
    u32 i;
    HitboxRect rect;

    animator = sprites->animators;
    info     = VSLobbyMenu__CharacterSelectSprites;
    for (i = 0; i < SPRITE_COUNT; i++, info++, animator++)
    {
        if (i == SPRITE_CURSOR)
            file = VSLobbyMenu__GetSharedSprite(1);
        else
            file = ((void **)assets)[info->file];

        SpriteUnknown__InitAnimator(animator, file, info->anim, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK, TRUE,
                                    SpriteUnknown__GetSpriteSizeFromAnim(file, TRUE, info->anim), info->paletteRow, info->oamPriority, info->oamOrder);
        animator->pos = info->pos;
        AnimatorSprite__ProcessAnimation(animator, NULL, NULL);

        if (i == SPRITE_SONIC || i == SPRITE_BLAZE || i == SPRITE_CURSOR)
            animator->flags |= ANIMATOR_FLAG_DISABLE_LOOPING | ANIMATOR_FLAG_DISABLE_SPRITE_PARTS;
        else
            animator->flags |= ANIMATOR_FLAG_DISABLE_SPRITE_PARTS;
    }

    AnimatorSprite__SetAnimation(&sprites->animators[SPRITE_SONIC], (u16)(VSLobbyMenu__CharacterSelectSprites[SPRITE_SONIC].anim + 1));

    touchField = VSLobbyMenu__GetTouchField();

    rect.left   = 0x2C;
    rect.top    = 0x44;
    rect.right  = 0x74;
    rect.bottom = 0xA0;
    TouchField__InitAreaShape(&sprites->touchAreas[0], NULL, TouchField__PointInRect, (const TouchRectUnknown *)&rect, NULL, NULL);
    TouchField__AddArea(touchField, &sprites->touchAreas[0], 0);
    sprites->touchAreas[0].responseFlags |= TOUCHAREA_RESPONSE_NO_BOUNDS_CHECK;

    rect.left   = 0x8C;
    rect.top    = 0x44;
    rect.right  = 0xD4;
    rect.bottom = 0xA0;
    TouchField__InitAreaShape(&sprites->touchAreas[1], NULL, TouchField__PointInRect, (const TouchRectUnknown *)&rect, NULL, NULL);
    TouchField__AddArea(touchField, &sprites->touchAreas[1], 0);
    sprites->touchAreas[1].responseFlags |= TOUCHAREA_RESPONSE_NO_BOUNDS_CHECK;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x24
	ldr r4, =VSLobbyMenu__CharacterSelectSprites
	str r0, [sp, #0x14]
	str r1, [sp, #0x18]
	mov r6, #0
	mov r5, r0
_02162486:
	cmp r6, #7
	bne _02162494
	mov r0, #1
	bl VSLobbyMenu__GetSharedSprite
	mov r7, r0
	b _0216249C
_02162494:
	ldrh r0, [r4, #0]
	lsl r1, r0, #2
	ldr r0, [sp, #0x18]
	ldr r7, [r0, r1]
_0216249C:
	ldrh r2, [r4, #2]
	mov r0, r7
	mov r1, #1
	bl SpriteUnknown__GetSpriteSizeFromAnim
	mov r1, #1
	str r1, [sp]
	str r0, [sp, #4]
	ldrb r0, [r4, #8]
	mov r3, #2
	mov r1, r7
	str r0, [sp, #8]
	ldrb r0, [r4, #9]
	lsl r3, r3, #0xa
	str r0, [sp, #0xc]
	ldrb r0, [r4, #0xa]
	str r0, [sp, #0x10]
	ldrh r2, [r4, #2]
	mov r0, r5
	bl SpriteUnknown__InitAnimator
	ldr r0, [r4, #4]
	mov r1, #0
	str r0, [r5, #8]
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	cmp r6, #4
	beq _021624E0
	cmp r6, #5
	beq _021624E0
	cmp r6, #7
	bne _021624EA
_021624E0:
	ldr r1, [r5, #0x3c]
	mov r0, #0xc
	orr r0, r1
	str r0, [r5, #0x3c]
	b _021624F2
_021624EA:
	ldr r1, [r5, #0x3c]
	mov r0, #8
	orr r0, r1
	str r0, [r5, #0x3c]
_021624F2:
	add r6, r6, #1
	add r4, #0xc
	add r5, #0x64
	cmp r6, #8
	blo _02162486
	mov r1, #0x19
	ldr r0, [sp, #0x14]
	lsl r1, r1, #4
	add r0, r0, r1
	ldr r1, =VSLobbyMenu__CharacterSelectSprites
	ldrh r1, [r1, #0x32]
	add r1, r1, #1
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	bl VSLobbyMenu__GetTouchField
	mov r4, r0
	mov r1, #0x32
	ldr r0, [sp, #0x14]
	lsl r1, r1, #4
	add r5, r0, r1
	mov r1, #0x2c
	add r0, sp, #0x1c
	strh r1, [r0]
	mov r1, #0x44
	strh r1, [r0, #2]
	mov r1, #0x74
	strh r1, [r0, #4]
	mov r1, #0xa0
	strh r1, [r0, #6]
	mov r1, #0
	str r1, [sp]
	ldr r2, =TouchField__PointInRect
	mov r0, r5
	add r3, sp, #0x1c
	str r1, [sp, #4]
	bl TouchField__InitAreaShape
	mov r0, r4
	mov r1, r5
	mov r2, #0
	bl TouchField__AddArea
	ldr r1, [r5, #0x14]
	mov r0, #0x80
	orr r0, r1
	str r0, [r5, #0x14]
	mov r1, #0xd6
	ldr r0, [sp, #0x14]
	lsl r1, r1, #2
	add r5, r0, r1
	mov r1, #0x8c
	add r0, sp, #0x1c
	strh r1, [r0]
	mov r1, #0x44
	strh r1, [r0, #2]
	mov r1, #0xd4
	strh r1, [r0, #4]
	mov r1, #0xa0
	strh r1, [r0, #6]
	mov r1, #0
	str r1, [sp]
	ldr r2, =TouchField__PointInRect
	mov r0, r5
	add r3, sp, #0x1c
	str r1, [sp, #4]
	bl TouchField__InitAreaShape
	mov r0, r4
	mov r1, r5
	mov r2, #0
	bl TouchField__AddArea
	ldr r1, [r5, #0x14]
	mov r0, #0x80
	orr r0, r1
	str r0, [r5, #0x14]
	add sp, #0x24
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Takes the areas out of the lobby's touch field and releases the sprites.
NONMATCH_FUNC void VSCharacterSelect__ReleaseSprites(VSCharacterSelectSprites *sprites)
{
#ifdef NON_MATCHING
    TouchField *touchField = VSLobbyMenu__GetTouchField();
    AnimatorSprite *animator;

    TouchField__RemoveArea(touchField, &sprites->touchAreas[0]);
    TouchField__RemoveArea(touchField, &sprites->touchAreas[1]);

    for (animator = sprites->animators; animator != &sprites->animators[SPRITE_COUNT]; animator++)
        AnimatorSprite__Release(animator);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	bl VSLobbyMenu__GetTouchField
	mov r1, #0x32
	lsl r1, r1, #4
	add r1, r5, r1
	mov r4, r0
	bl TouchField__RemoveArea
	mov r1, #0xd6
	lsl r1, r1, #2
	mov r0, r4
	add r1, r5, r1
	bl TouchField__RemoveArea
	mov r0, #0x32
	lsl r0, r0, #4
	beq _021625D4
	add r4, r5, r0
_021625C8:
	mov r0, r5
	bl AnimatorSprite__Release
	add r5, #0x64
	cmp r5, r4
	bne _021625C8
_021625D4:
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The window behind the characters, made of sprites; it opens from nothing.
NONMATCH_FUNC void VSCharacterSelect__InitWindow(VSCharacterSelectWindow *window)
{
#ifdef NON_MATCHING
    void *background = VSLobbyMenu__GetSharedSprite(0);

    FontWindowFrame__Init(&window->frame);
    FontWindowFrame__SetupSprites(&window->frame, 0, background, FONTWINDOWFRAME_FLAG_NONE, WINDOW_X, WINDOW_Y, WINDOW_WIDTH, WINDOW_HEIGHT, TRUE, WINDOW_PRIORITY,
                                  WINDOW_ORDER, WINDOW_PALETTE);
    window->scaleX = SCALE_ONE;
#else
    // clang-format off
	push {r3, r4, r5, lr}
	sub sp, #0x20
	mov r5, r0
	mov r0, #0
	bl VSLobbyMenu__GetSharedSprite
	mov r4, r0
	mov r0, r5
	bl FontWindowFrame__Init
	mov r0, #3
	str r0, [sp]
	mov r0, #4
	str r0, [sp, #4]
	mov r0, #0x1a
	str r0, [sp, #8]
	mov r0, #0x11
	str r0, [sp, #0xc]
	mov r0, #1
	str r0, [sp, #0x10]
	str r0, [sp, #0x14]
	mov r0, #0x1f
	str r0, [sp, #0x18]
	mov r0, #9
	mov r1, #0
	str r0, [sp, #0x1c]
	mov r0, r5
	mov r2, r4
	mov r3, r1
	bl FontWindowFrame__SetupSprites
	mov r0, #1
	lsl r0, r0, #0xc
	strh r0, [r5, #0x38]
	add sp, #0x20
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases the window.
NONMATCH_FUNC void VSCharacterSelect__ReleaseWindow(VSCharacterSelectWindow *window)
{
#ifdef NON_MATCHING
    FontWindowFrame__Release(&window->frame);
#else
    // clang-format off
	ldr r3, =FontWindowFrame__Release
	bx r3
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Makes the chosen character bounce and animates the sprites.
NONMATCH_FUNC void VSCharacterSelect__Animate(VSCharacterSelect *work)
{
#ifdef NON_MATCHING
    AnimatorSprite *animator;
    s32 bounce = work->menu.bounce;

    if (bounce < ARROW_END - ARROW_STEP)
        bounce += ARROW_STEP;
    else
        bounce = ARROW_END;
    work->menu.bounce = bounce;

    for (animator = work->sprites.animators; animator != &work->sprites.animators[SPRITE_COUNT]; animator++)
        AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r5, r0
	add r0, #0x1c
	mov r1, #0xc
	ldrsh r2, [r0, r1]
	lsl r1, r1, #9
	add r5, #0x3c
	cmp r2, r1
	bge _02162642
	mov r1, #2
	lsl r1, r1, #0xa
	add r1, r2, r1
	b _02162646
_02162642:
	mov r1, #2
	lsl r1, r1, #0xc
_02162646:
	strh r1, [r0, #0xc]
	mov r0, #0x32
	lsl r0, r0, #4
	beq _02162662
	mov r6, #0
	add r4, r5, r0
_02162652:
	mov r0, r5
	mov r1, r6
	mov r2, r6
	bl AnimatorSprite__ProcessAnimation
	add r5, #0x64
	cmp r5, r4
	bne _02162652
_02162662:
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Puts the marks of both players on their characters and draws the screen.
NONMATCH_FUNC void VSCharacterSelect__Draw(VSCharacterSelect *work)
{
#ifdef NON_MATCHING
    VSCharacterSelectMenuState *menu = &work->menu;
    VSCharacterSelectWindow *window  = &work->window;
    AnimatorSprite *sprites          = work->sprites.animators;
    AnimatorSprite *mark             = &sprites[SPRITE_OWN_MARK];
    AnimatorSprite *selected         = NULL;
    AnimatorSprite *otherMark;
    AnimatorSprite *animator;
    const VSLobbySpriteInfo *info;
    const VSLobbySpriteInfo *otherInfo;

    switch (menu->cursor)
    {
        case SELECTION_SONIC:
        case SELECTION_SONIC_GIVEN:
            info     = &VSLobbyMenu__CharacterSelectSprites[SPRITE_SONIC];
            selected = &sprites[SPRITE_SONIC];
            break;

        case SELECTION_BLAZE:
        case SELECTION_BLAZE_GIVEN:
            info     = &VSLobbyMenu__CharacterSelectSprites[SPRITE_BLAZE];
            selected = &sprites[SPRITE_BLAZE];
            break;

        default:
            mark->flags |= ANIMATOR_FLAG_DISABLE_DRAW;
            break;
    }

    if (menu->cursor >= SELECTION_SONIC && menu->cursor <= SELECTION_BLAZE_GIVEN)
    {
        mark->pos = info->pos;
        mark->flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
    }

    if (selected != NULL)
    {
        s32 offset = menu->bounce >> FX32_SHIFT;

        selected->pos.x = info->pos.x - offset;
        selected->pos.y = info->pos.y - offset;
    }

    otherMark = &sprites[SPRITE_OTHER_MARK];
    switch (menu->other)
    {
        case SELECTION_SONIC_GIVEN:
            otherInfo        = &VSLobbyMenu__CharacterSelectSprites[SPRITE_OTHER_SONIC_INFO];
            otherMark->pos = otherInfo->pos;
            otherMark->flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
            break;

        case SELECTION_BLAZE_GIVEN:
            otherInfo        = &VSLobbyMenu__CharacterSelectSprites[SPRITE_OTHER_BLAZE_INFO];
            otherMark->pos = otherInfo->pos;
            otherMark->flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
            break;

        default:
            otherMark->flags |= ANIMATOR_FLAG_DISABLE_DRAW;
            break;
    }

    if ((work->flags & DRAW_FLAG_SPRITES) != 0)
    {
        for (animator = sprites; animator != &sprites[SPRITE_COUNT]; animator++)
            AnimatorSprite__DrawFrame(animator);
    }

    if ((work->flags & DRAW_FLAG_WINDOW) != 0)
    {
        if (window->scaleX > 0 && window->scaleY > 0)
        {
            FontWindowFrame__SetSpriteScale(&window->frame, window->scaleX, window->scaleY, WINDOW_PIVOT_X, WINDOW_PIVOT_Y);
            FontWindowFrame__Draw(&window->frame);
        }
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #8
	str r0, [sp, #4]
	mov r4, r0
	add r0, #0x1c
	mov r2, #0xf3
	mov r6, #0x4b
	ldr r1, [sp, #4]
	lsl r2, r2, #2
	add r7, r1, r2
	ldr r5, [r0, #4]
	add r4, #0x3c
	lsl r6, r6, #2
	mov r2, #0
	add r1, r4, r6
	cmp r5, #5
	bhi _021626AA
	add r5, r5, r5
	add r5, pc
	ldrh r5, [r5, #6]
	lsl r5, r5, #0x10
	asr r5, r5, #0x10
	add pc, r5
_02162692:
	.hword _021626AA - _02162692 - 2
	.hword _021626AA - _02162692 - 2
	.hword _0216269E - _02162692 - 2
	.hword _021626A4 - _02162692 - 2
	.hword _0216269E - _02162692 - 2
	.hword _021626A4 - _02162692 - 2
_0216269E:
	ldr r3, =0x0217DEC8
	add r6, #0x64
	b _021626B4
_021626A4:
	ldr r3, =0x0217DED4
	add r6, #0xc8
	b _021626B4
_021626AA:
	ldr r6, [r1, #0x3c]
	mov r5, #1
	orr r5, r6
	str r5, [r1, #0x3c]
	b _021626C2
_021626B4:
	ldr r5, [r3, #4]
	add r2, r4, r6
	str r5, [r1, #8]
	ldr r6, [r1, #0x3c]
	mov r5, #1
	bic r6, r5
	str r6, [r1, #0x3c]
_021626C2:
	cmp r2, #0
	beq _021626DC
	mov r1, #0xc
	ldrsh r1, [r0, r1]
	mov r5, #4
	ldrsh r5, [r3, r5]
	asr r1, r1, #0xc
	sub r5, r5, r1
	strh r5, [r2, #8]
	mov r5, #6
	ldrsh r3, [r3, r5]
	sub r1, r3, r1
	strh r1, [r2, #0xa]
_021626DC:
	ldr r0, [r0, #8]
	mov r1, r4
	add r1, #0xc8
	cmp r0, #4
	beq _021626EC
	cmp r0, #5
	beq _021626F0
	b _021626F4
_021626EC:
	ldr r3, =VSLobbyMenu__CharacterSelectSprites
	b _021626FE
_021626F0:
	ldr r3, =0x0217DEA4
	b _021626FE
_021626F4:
	ldr r2, [r1, #0x3c]
	mov r0, #1
	orr r0, r2
	str r0, [r1, #0x3c]
	b _0216270A
_021626FE:
	ldr r0, [r3, #4]
	str r0, [r1, #8]
	ldr r2, [r1, #0x3c]
	mov r0, #1
	bic r2, r0
	str r2, [r1, #0x3c]
_0216270A:
	ldr r0, [sp, #4]
	ldrh r1, [r0, #0x14]
	mov r0, #4
	tst r0, r1
	beq _02162728
	mov r0, #0x32
	lsl r0, r0, #4
	beq _02162728
	add r5, r4, r0
_0216271C:
	mov r0, r4
	bl AnimatorSprite__DrawFrame
	add r4, #0x64
	cmp r4, r5
	bne _0216271C
_02162728:
	ldr r0, [sp, #4]
	ldrh r1, [r0, #0x14]
	mov r0, #2
	tst r0, r1
	beq _02162754
	mov r0, #0x38
	ldrsh r1, [r7, r0]
	cmp r1, #0
	ble _02162754
	mov r0, #0x3a
	ldrsh r2, [r7, r0]
	cmp r2, #0
	ble _02162754
	mov r0, #0x44
	str r0, [sp]
	mov r0, r7
	mov r3, #0x68
	bl FontWindowFrame__SetSpriteScale
	mov r0, r7
	bl FontWindowFrame__Draw
_02162754:
	add sp, #8
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets up the sprites and the window.
NONMATCH_FUNC void VSCharacterSelect__State_Init(VSCharacterSelect *work)
{
#ifdef NON_MATCHING
    VSCharacterSelect__InitSprites(&work->sprites, &work->assets);
    VSCharacterSelect__InitWindow(&work->window);
    VSLobbyMenu__SetStatus(LOBBY_MESSAGE_CHOOSE_CHARACTER, 0);
    work->flags |= DRAW_FLAG_WINDOW;
    VSCharacterSelect__SetState(work, VSCharacterSelect__State_Open);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	mov r1, r4
	add r0, #0x3c
	add r1, #0x30
	bl VSCharacterSelect__InitSprites
	mov r0, #0xf3
	lsl r0, r0, #2
	mov r1, r4
	add r0, r4, r0
	add r1, #0x30
	bl VSCharacterSelect__InitWindow
	mov r0, #5
	mov r1, #0
	bl VSLobbyMenu__SetStatus
	ldrh r1, [r4, #0x14]
	mov r0, #2
	orr r0, r1
	strh r0, [r4, #0x14]
	ldr r1, =VSCharacterSelect__State_Open
	mov r0, r4
	bl VSCharacterSelect__SetState
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The window opens.
NONMATCH_FUNC void VSCharacterSelect__State_Open(VSCharacterSelect *work)
{
#ifdef NON_MATCHING
    if (work->timer > OPEN_TIME)
    {
        work->sprites.touchAreas[0].responseFlags &= ~TOUCHAREA_RESPONSE_NO_BOUNDS_CHECK;
        work->sprites.touchAreas[1].responseFlags &= ~TOUCHAREA_RESPONSE_NO_BOUNDS_CHECK;
        work->window.scaleY = SCALE_ONE;
        work->flags |= DRAW_FLAG_ANIMATE | DRAW_FLAG_WINDOW | DRAW_FLAG_SPRITES;
        VSCharacterSelect__SetState(work, VSCharacterSelect__State_Choose);
    }
    else
    {
        work->window.scaleY = (work->timer << FX32_SHIFT) / OPEN_TIME;
    }
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r1, #0xf3
	lsl r1, r1, #2
	mov r2, r0
	ldr r3, [r0, #0x10]
	add r4, r0, r1
	add r2, #0x3c
	cmp r3, #0xc
	bls _021627E8
	mov r3, r1
	sub r3, #0x98
	ldr r6, [r2, r3]
	mov r5, #0x80
	mov r3, r1
	bic r6, r5
	sub r3, #0x98
	str r6, [r2, r3]
	mov r3, r1
	sub r3, #0x60
	ldr r3, [r2, r3]
	sub r1, #0x60
	bic r3, r5
	str r3, [r2, r1]
	mov r1, #1
	lsl r1, r1, #0xc
	strh r1, [r4, #0x3a]
	ldrh r2, [r0, #0x14]
	mov r1, #7
	orr r1, r2
	strh r1, [r0, #0x14]
	ldr r1, =VSCharacterSelect__State_Choose
	bl VSCharacterSelect__SetState
	pop {r4, r5, r6, pc}
_021627E8:
	lsl r0, r3, #0xc
	mov r1, #0xc
	bl _u32_div_f
	strh r0, [r4, #0x3a]
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The player moves between the two characters and asks for one.
NONMATCH_FUNC void VSCharacterSelect__State_Choose(VSCharacterSelect *work)
{
#ifdef NON_MATCHING
    AnimatorSprite *sprites          = work->sprites.animators;
    VSCharacterSelectMenuState *menu = &work->menu;
    BOOL moved                       = FALSE;
    const VSLobbySpriteInfo *info;

    if (work->cancelled)
    {
        work->flags &= ~DRAW_FLAG_SPRITES;
        VSCharacterSelect__SetState(work, VSCharacterSelect__State_Close);
        return;
    }

    if (VSLobbyMenu__IsTimeUp())
    {
        menu->timeUp = TRUE;
        work->flags &= ~DRAW_FLAG_SPRITES;
        VSCharacterSelect__SetState(work, VSCharacterSelect__State_Close);
        return;
    }

    switch (VSLobbyMenu__GetOpponentCharacter())
    {
        case 1:
            menu->other = SELECTION_SONIC_GIVEN;
            break;

        case 2:
            menu->other = SELECTION_BLAZE_GIVEN;
            break;
    }

    if ((padInput.btnPressRepeat & PAD_KEY_LEFT) != 0 || (padInput.btnPressRepeat & PAD_KEY_RIGHT) != 0)
    {
        if (menu->cursor == SELECTION_SONIC)
            menu->cursor = SELECTION_BLAZE;
        else
            menu->cursor = SELECTION_SONIC;
        moved = TRUE;
    }
    else if ((work->sprites.touchAreas[0].responseFlags & TOUCHAREA_RESPONSE_ENTERED_AREA_ALT) != 0)
    {
        menu->cursor = SELECTION_SONIC;
        moved        = TRUE;
    }
    else if ((work->sprites.touchAreas[1].responseFlags & TOUCHAREA_RESPONSE_ENTERED_AREA_ALT) != 0)
    {
        menu->cursor = SELECTION_BLAZE;
        moved        = TRUE;
    }

    if (moved)
    {
        menu->bounce = 0;

        if (menu->cursor == SELECTION_SONIC)
        {
            AnimatorSprite__SetAnimation(&sprites[SPRITE_SONIC], (u16)(VSLobbyMenu__CharacterSelectSprites[SPRITE_SONIC].anim + 1));
            AnimatorSprite__SetAnimation(&sprites[SPRITE_BLAZE], VSLobbyMenu__CharacterSelectSprites[SPRITE_BLAZE].anim);
            sprites[SPRITE_BLAZE].pos = VSLobbyMenu__CharacterSelectSprites[SPRITE_BLAZE].pos;
        }
        else
        {
            AnimatorSprite__SetAnimation(&sprites[SPRITE_BLAZE], (u16)(VSLobbyMenu__CharacterSelectSprites[SPRITE_BLAZE].anim + 1));
            AnimatorSprite__SetAnimation(&sprites[SPRITE_SONIC], VSLobbyMenu__CharacterSelectSprites[SPRITE_SONIC].anim);
            sprites[SPRITE_SONIC].pos = VSLobbyMenu__CharacterSelectSprites[SPRITE_SONIC].pos;
        }

        PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
    }

    switch (menu->cursor)
    {
        case SELECTION_SONIC:
            info = &VSLobbyMenu__CharacterSelectSprites[SPRITE_SONIC];
            break;

        case SELECTION_BLAZE:
            info = &VSLobbyMenu__CharacterSelectSprites[SPRITE_BLAZE];
            break;
    }

    // the cursor is always on one of the two here
    sprites[SPRITE_CURSOR].pos.x = info->pos.x + CURSOR_OFFSET_X;
    sprites[SPRITE_CURSOR].pos.y = info->pos.y + CURSOR_OFFSET_Y;

    if ((padInput.btnPress & (PAD_BUTTON_A | PAD_BUTTON_START | PAD_BUTTON_X | PAD_BUTTON_Y)) != 0)
    {
        switch (menu->cursor)
        {
            case SELECTION_SONIC:
                VSLobbyMenu__ChooseCharacter(0);
                break;

            case SELECTION_BLAZE:
                VSLobbyMenu__ChooseCharacter(1);
                break;

            default:
                return;
        }

        VSCharacterSelect__SetState(work, VSCharacterSelect__State_AwaitAnswer);
    }
    else if ((work->sprites.touchAreas[0].responseFlags & TOUCHAREA_RESPONSE_40000) != 0)
    {
        if (menu->cursor == SELECTION_SONIC)
        {
            VSLobbyMenu__ChooseCharacter(0);
            VSCharacterSelect__SetState(work, VSCharacterSelect__State_AwaitAnswer);
        }
    }
    else if ((work->sprites.touchAreas[1].responseFlags & TOUCHAREA_RESPONSE_40000) != 0)
    {
        if (menu->cursor == SELECTION_BLAZE)
        {
            VSLobbyMenu__ChooseCharacter(1);
            VSCharacterSelect__SetState(work, VSCharacterSelect__State_AwaitAnswer);
        }
    }
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xc
	mov r6, r0
	mov r1, #0
	str r1, [sp, #8]
	mov r4, r6
	mov r5, r6
	ldr r1, [r6, #0x18]
	add r4, #0x3c
	add r5, #0x1c
	cmp r1, #0
	beq _02162822
	ldrh r2, [r6, #0x14]
	mov r1, #4
	bic r2, r1
	ldr r1, =VSCharacterSelect__State_Close
	strh r2, [r6, #0x14]
	bl VSCharacterSelect__SetState
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
_02162822:
	bl VSLobbyMenu__IsTimeUp
	cmp r0, #0
	beq _02162842
	mov r0, #1
	str r0, [r6, #0x2c]
	ldrh r1, [r6, #0x14]
	mov r0, #4
	bic r1, r0
	strh r1, [r6, #0x14]
	ldr r1, =VSCharacterSelect__State_Close
	mov r0, r6
	bl VSCharacterSelect__SetState
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
_02162842:
	bl VSLobbyMenu__GetOpponentCharacter
	cmp r0, #1
	beq _02162850
	cmp r0, #2
	beq _02162856
	b _0216285A
_02162850:
	mov r0, #4
	str r0, [r5, #8]
	b _0216285A
_02162856:
	mov r0, #5
	str r0, [r5, #8]
_0216285A:
	ldr r0, =padInput
	mov r1, #0x20
	ldrh r0, [r0, #8]
	tst r1, r0
	bne _0216286A
	mov r3, #0x10
	tst r0, r3
	beq _02162884
_0216286A:
	ldr r0, [r5, #4]
	cmp r0, #2
	bne _0216287A
	mov r0, #3
	str r0, [r5, #4]
	mov r0, #1
	str r0, [sp, #8]
	b _021628AC
_0216287A:
	mov r0, #2
	str r0, [r5, #4]
	mov r0, #1
	str r0, [sp, #8]
	b _021628AC
_02162884:
	mov r0, #0xcd
	lsl r0, r0, #2
	ldr r2, [r4, r0]
	lsl r1, r3, #0x12
	tst r1, r2
	beq _0216289A
	mov r0, #2
	str r0, [r5, #4]
	mov r0, #1
	str r0, [sp, #8]
	b _021628AC
_0216289A:
	add r0, #0x38
	ldr r1, [r4, r0]
	lsl r0, r3, #0x12
	tst r0, r1
	beq _021628AC
	mov r0, #3
	str r0, [r5, #4]
	mov r0, #1
	str r0, [sp, #8]
_021628AC:
	ldr r0, [sp, #8]
	cmp r0, #0
	beq _02162916
	mov r0, #0
	strh r0, [r5, #0xc]
	ldr r0, [r5, #4]
	cmp r0, #2
	bne _021628E6
	ldr r1, =0x0217DEC8
	mov r0, #0x19
	ldrh r1, [r1, #2]
	lsl r0, r0, #4
	add r0, r4, r0
	add r1, r1, #1
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	ldr r7, =0x0217DED4
	mov r0, #0x7d
	lsl r0, r0, #2
	add r0, r4, r0
	ldrh r1, [r7, #2]
	str r0, [sp]
	bl AnimatorSprite__SetAnimation
	ldr r1, [r7, #4]
	ldr r0, [sp]
	b _0216290E
_021628E6:
	ldr r1, =0x0217DED4
	mov r0, #0x7d
	ldrh r1, [r1, #2]
	lsl r0, r0, #2
	add r0, r4, r0
	add r1, r1, #1
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	ldr r7, =0x0217DEC8
	mov r0, #0x19
	lsl r0, r0, #4
	add r0, r4, r0
	ldrh r1, [r7, #2]
	str r0, [sp, #4]
	bl AnimatorSprite__SetAnimation
	ldr r1, [r7, #4]
	ldr r0, [sp, #4]
_0216290E:
	str r1, [r0, #8]
	mov r0, #2
	bl PlaySysMenuNavSfx
_02162916:
	ldr r0, [r5, #4]
	cmp r0, #2
	beq _02162922
	cmp r0, #3
	beq _02162926
	b _02162928
_02162922:
	ldr r7, =0x0217DEC8
	b _02162928
_02162926:
	ldr r7, =0x0217DED4
_02162928:
	mov r3, #4
	ldrsh r2, [r7, r3]
	mov r1, #0xaf
	lsl r1, r1, #2
	add r0, r4, r1
	add r2, r2, #4
	strh r2, [r0, #8]
	mov r2, #6
	ldrsh r2, [r7, r2]
	add r2, #8
	strh r2, [r0, #0xa]
	ldr r0, =padInput
	ldrh r2, [r0, #4]
	ldr r0, =0x00000C09
	tst r0, r2
	beq _02162970
	ldr r0, [r5, #4]
	cmp r0, #2
	beq _02162956
	cmp r0, #3
	beq _0216295E
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
_02162956:
	mov r0, #0
	bl VSLobbyMenu__ChooseCharacter
	b _02162964
_0216295E:
	mov r0, #1
	bl VSLobbyMenu__ChooseCharacter
_02162964:
	ldr r1, =VSCharacterSelect__State_AwaitAnswer
	mov r0, r6
	bl VSCharacterSelect__SetState
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
_02162970:
	mov r0, r1
	add r0, #0x78
	ldr r2, [r4, r0]
	lsl r0, r3, #0x10
	tst r0, r2
	beq _02162994
	ldr r0, [r5, #4]
	cmp r0, #2
	bne _021629B2
	mov r0, #0
	bl VSLobbyMenu__ChooseCharacter
	ldr r1, =VSCharacterSelect__State_AwaitAnswer
	mov r0, r6
	bl VSCharacterSelect__SetState
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
_02162994:
	add r1, #0xb0
	ldr r1, [r4, r1]
	lsl r0, r3, #0x10
	tst r0, r1
	beq _021629B2
	ldr r0, [r5, #4]
	cmp r0, #3
	bne _021629B2
	mov r0, #1
	bl VSLobbyMenu__ChooseCharacter
	ldr r1, =VSCharacterSelect__State_AwaitAnswer
	mov r0, r6
	bl VSCharacterSelect__SetState
_021629B2:
	add sp, #0xc
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits to know if the character can be had.
NONMATCH_FUNC void VSCharacterSelect__State_AwaitAnswer(VSCharacterSelect *work)
{
#ifdef NON_MATCHING
    AnimatorSprite *sprites          = work->sprites.animators;
    VSCharacterSelectMenuState *menu = &work->menu;
    AnimatorSprite *animator;
    const VSLobbySpriteInfo *info;

    if (work->cancelled)
    {
        work->flags &= ~DRAW_FLAG_SPRITES;
        VSCharacterSelect__SetState(work, VSCharacterSelect__State_Close);
        return;
    }

    switch (VSLobbyMenu__GetCharacterAnswer())
    {
        case 0:
            break;

        case 1:
            switch (menu->cursor)
            {
                case SELECTION_SONIC:
                    menu->cursor = SELECTION_SONIC_GIVEN;
                    animator     = &sprites[SPRITE_SONIC];
                    info         = &VSLobbyMenu__CharacterSelectSprites[SPRITE_SONIC];
                    break;

                case SELECTION_BLAZE:
                    menu->cursor = SELECTION_BLAZE_GIVEN;
                    animator     = &sprites[SPRITE_BLAZE];
                    info         = &VSLobbyMenu__CharacterSelectSprites[SPRITE_BLAZE];
                    break;
            }

            AnimatorSprite__SetAnimation(animator, (u16)(info->anim + 2));
            AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
            PlaySysMenuNavSfx(SYSSOUND_MENUNAV_DECIDE);
            VSCharacterSelect__SetState(work, VSCharacterSelect__State_ShowChoice);
            break;

        case 2:
            switch (menu->cursor)
            {
                case SELECTION_SONIC:
                    menu->other = SELECTION_SONIC_GIVEN;
                    info        = &VSLobbyMenu__CharacterSelectSprites[SPRITE_SONIC];
                    animator    = &sprites[SPRITE_SONIC];
                    break;

                case SELECTION_BLAZE:
                    menu->other = SELECTION_BLAZE_GIVEN;
                    info        = &VSLobbyMenu__CharacterSelectSprites[SPRITE_BLAZE];
                    animator    = &sprites[SPRITE_BLAZE];
                    break;
            }

            AnimatorSprite__SetAnimation(animator, (u16)(info->anim + 1));
            AnimatorSprite__ProcessAnimation(animator, NULL, NULL);
            PlaySysSfx(SYS_SFX_TAKEN);
            VSCharacterSelect__SetState(work, VSCharacterSelect__State_Choose);
            break;
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r6, r0
	ldr r1, [r6, #0x18]
	mov r4, r6
	mov r5, r6
	add r4, #0x3c
	add r5, #0x1c
	cmp r1, #0
	beq _021629F2
	ldrh r2, [r6, #0x14]
	mov r1, #4
	bic r2, r1
	ldr r1, =VSCharacterSelect__State_Close
	strh r2, [r6, #0x14]
	bl VSCharacterSelect__SetState
	pop {r3, r4, r5, r6, r7, pc}
_021629F2:
	bl VSLobbyMenu__GetCharacterAnswer
	cmp r0, #0
	beq _02162AAA
	cmp r0, #1
	beq _02162A04
	cmp r0, #2
	beq _02162A58
	pop {r3, r4, r5, r6, r7, pc}
_02162A04:
	ldr r0, [r5, #4]
	cmp r0, #2
	beq _02162A10
	cmp r0, #3
	beq _02162A20
	b _02162A2E
_02162A10:
	mov r0, #4
	str r0, [r5, #4]
	mov r0, #0x19
	lsl r0, r0, #4
	add r7, r4, r0
	ldr r0, =0x0217DEC8
	str r0, [sp]
	b _02162A2E
_02162A20:
	mov r0, #5
	str r0, [r5, #4]
	mov r0, #0x7d
	lsl r0, r0, #2
	add r7, r4, r0
	ldr r0, =0x0217DED4
	str r0, [sp]
_02162A2E:
	ldr r1, [sp]
	mov r0, r7
	ldrh r1, [r1, #2]
	add r1, r1, #2
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	mov r1, #0
	mov r0, r7
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0
	bl PlaySysMenuNavSfx
	ldr r1, =VSCharacterSelect__State_ShowChoice
	mov r0, r6
	bl VSCharacterSelect__SetState
	pop {r3, r4, r5, r6, r7, pc}
_02162A58:
	ldr r0, [r5, #4]
	cmp r0, #2
	beq _02162A64
	cmp r0, #3
	beq _02162A74
	b _02162A82
_02162A64:
	mov r0, #4
	str r0, [r5, #8]
	ldr r0, =0x0217DEC8
	str r0, [sp]
	mov r0, #0x19
	lsl r0, r0, #4
	add r7, r4, r0
	b _02162A82
_02162A74:
	mov r0, #5
	str r0, [r5, #8]
	ldr r0, =0x0217DED4
	str r0, [sp]
	mov r0, #0x7d
	lsl r0, r0, #2
	add r7, r4, r0
_02162A82:
	ldr r1, [sp]
	mov r0, r7
	ldrh r1, [r1, #2]
	add r1, r1, #1
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	mov r1, #0
	mov r0, r7
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #4
	bl PlaySysSfx
	ldr r1, =VSCharacterSelect__State_Choose
	mov r0, r6
	bl VSCharacterSelect__SetState
_02162AAA:
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The character that was given is shown for a while.
NONMATCH_FUNC void VSCharacterSelect__State_ShowChoice(VSCharacterSelect *work)
{
#ifdef NON_MATCHING
    if (work->cancelled)
    {
        work->flags &= ~DRAW_FLAG_SPRITES;
        VSCharacterSelect__SetState(work, VSCharacterSelect__State_Close);
    }
    else if (work->timer > SHOW_CHOICE_TIME)
    {
        work->flags &= ~DRAW_FLAG_SPRITES;
        VSCharacterSelect__SetState(work, VSCharacterSelect__State_Close);
    }
#else
    // clang-format off
	push {r3, lr}
	ldr r1, [r0, #0x18]
	cmp r1, #0
	beq _02162AD8
	ldrh r2, [r0, #0x14]
	mov r1, #4
	bic r2, r1
	ldr r1, =VSCharacterSelect__State_Close
	strh r2, [r0, #0x14]
	bl VSCharacterSelect__SetState
	pop {r3, pc}
_02162AD8:
	ldr r1, [r0, #0x10]
	cmp r1, #0x20
	bls _02162AEC
	ldrh r2, [r0, #0x14]
	mov r1, #4
	bic r2, r1
	ldr r1, =VSCharacterSelect__State_Close
	strh r2, [r0, #0x14]
	bl VSCharacterSelect__SetState
_02162AEC:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The window closes.
NONMATCH_FUNC void VSCharacterSelect__State_Close(VSCharacterSelect *work)
{
#ifdef NON_MATCHING
    if (work->timer > OPEN_TIME)
    {
        work->window.scaleY = 0;
        work->flags &= ~(DRAW_FLAG_ANIMATE | DRAW_FLAG_WINDOW | DRAW_FLAG_SPRITES);

        if (work->cancelled)
            VSCharacterSelect__SetState(work, VSCharacterSelect__State_Closed);
        else if (work->menu.timeUp)
            VSCharacterSelect__SetState(work, VSCharacterSelect__State_TimeUp);
        else
            VSCharacterSelect__SetState(work, VSCharacterSelect__State_Closed);
    }
    else
    {
        work->window.scaleY = ((OPEN_TIME - work->timer) << FX32_SHIFT) / OPEN_TIME;
    }
#else
    // clang-format off
	push {r4, lr}
	mov r1, #0xf3
	lsl r1, r1, #2
	ldr r2, [r0, #0x10]
	add r4, r0, r1
	cmp r2, #0xc
	bls _02162B32
	mov r1, #0
	strh r1, [r4, #0x3a]
	ldrh r2, [r0, #0x14]
	mov r1, #7
	bic r2, r1
	strh r2, [r0, #0x14]
	ldr r1, [r0, #0x18]
	cmp r1, #0
	beq _02162B1C
	ldr r1, =VSCharacterSelect__State_Closed
	bl VSCharacterSelect__SetState
	pop {r4, pc}
_02162B1C:
	ldr r1, [r0, #0x2c]
	cmp r1, #0
	beq _02162B2A
	ldr r1, =VSCharacterSelect__State_TimeUp
	bl VSCharacterSelect__SetState
	pop {r4, pc}
_02162B2A:
	ldr r1, =VSCharacterSelect__State_Closed
	bl VSCharacterSelect__SetState
	pop {r4, pc}
_02162B32:
	mov r1, #0xc
	sub r0, r1, r2
	lsl r0, r0, #0xc
	bl _u32_div_f
	strh r0, [r4, #0x3a]
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases what the screen showed.
NONMATCH_FUNC void VSCharacterSelect__State_Closed(VSCharacterSelect *work)
{
#ifdef NON_MATCHING
    Task **task;

    work->flags &= ~(DRAW_FLAG_ANIMATE | DRAW_FLAG_WINDOW | DRAW_FLAG_SPRITES);
    VSCharacterSelect__ReleaseWindow(&work->window);
    VSCharacterSelect__ReleaseSprites(&work->sprites);

    for (task = work->tasks; task != &work->tasks[TASK_COUNT]; task++)
    {
        DestroyTask(*task);
        *task = NULL;
    }

    if (!work->cancelled)
        work->menu.status = VSCHARACTERSELECT_STATUS_CLOSED;
    else
        work->menu.status = VSCHARACTERSELECT_STATUS_ABORTED;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r6, r0
	ldrh r1, [r6, #0x14]
	str r0, [sp]
	add r0, #0x1c
	str r0, [sp]
	mov r0, #7
	bic r1, r0
	mov r0, #0xf3
	lsl r0, r0, #2
	add r0, r6, r0
	strh r1, [r6, #0x14]
	bl VSCharacterSelect__ReleaseWindow
	mov r0, r6
	add r0, #0x3c
	bl VSCharacterSelect__ReleaseSprites
	mov r5, r6
	mov r0, #0xc
	beq _02162B84
	mov r4, r6
	mov r7, #0
	add r4, #0xc
_02162B78:
	ldr r0, [r5, #0]
	bl DestroyTask
	stmia r5!, {r7}
	cmp r5, r4
	bne _02162B78
_02162B84:
	ldr r0, [r6, #0x18]
	cmp r0, #0
	bne _02162B92
	ldr r0, [sp]
	mov r1, #2
	str r1, [r0]
	pop {r3, r4, r5, r6, r7, pc}
_02162B92:
	ldr r0, [sp]
	mov r1, #4
	str r1, [r0]
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The time to choose is over: Sonic is asked for.
NONMATCH_FUNC void VSCharacterSelect__State_TimeUp(VSCharacterSelect *work)
{
#ifdef NON_MATCHING
    VSLobbyMenu__ChooseCharacter(0);
    VSCharacterSelect__SetState(work, VSCharacterSelect__State_TimeUpAwait);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	mov r0, #0
	bl VSLobbyMenu__ChooseCharacter
	ldr r1, =VSCharacterSelect__State_TimeUpAwait
	mov r0, r4
	bl VSCharacterSelect__SetState
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Waits for the answer; if Sonic is taken, Blaze is asked for.
NONMATCH_FUNC void VSCharacterSelect__State_TimeUpAwait(VSCharacterSelect *work)
{
#ifdef NON_MATCHING
    if (work->cancelled)
        VSCharacterSelect__SetState(work, VSCharacterSelect__State_Closed);

    switch (VSLobbyMenu__GetCharacterAnswer())
    {
        case 0:
            break;

        case 1:
            VSCharacterSelect__SetState(work, VSCharacterSelect__State_Closed);
            break;

        case 2:
            VSCharacterSelect__SetState(work, VSCharacterSelect__State_TimeUpRetry);
            break;
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	ldr r1, [r4, #0x18]
	cmp r1, #0
	beq _02162BC4
	ldr r1, =VSCharacterSelect__State_Closed
	bl VSCharacterSelect__SetState
_02162BC4:
	bl VSLobbyMenu__GetCharacterAnswer
	cmp r0, #0
	beq _02162BE8
	cmp r0, #1
	beq _02162BD6
	cmp r0, #2
	beq _02162BE0
	pop {r4, pc}
_02162BD6:
	ldr r1, =VSCharacterSelect__State_Closed
	mov r0, r4
	bl VSCharacterSelect__SetState
	pop {r4, pc}
_02162BE0:
	ldr r1, =VSCharacterSelect__State_TimeUpRetry
	mov r0, r4
	bl VSCharacterSelect__SetState
_02162BE8:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Asks for Blaze.
NONMATCH_FUNC void VSCharacterSelect__State_TimeUpRetry(VSCharacterSelect *work)
{
#ifdef NON_MATCHING
    VSLobbyMenu__ChooseCharacter(1);
    VSCharacterSelect__SetState(work, VSCharacterSelect__State_TimeUpAwait);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	mov r0, #1
	bl VSLobbyMenu__ChooseCharacter
	ldr r1, =VSCharacterSelect__State_TimeUpAwait
	mov r0, r4
	bl VSCharacterSelect__SetState
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The screen's task.
NONMATCH_FUNC void VSCharacterSelect__Main1(void)
{
#ifdef NON_MATCHING
    VSCharacterSelect *work = VSLobbyMenu__sVars.characterSelect;

    if (work->state != NULL)
        work->state(work);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =VSLobbyMenu__sVars
	ldr r0, [r0, #4]
	ldr r1, [r0, #0xc]
	cmp r1, #0
	beq _02162C1A
	blx r1
_02162C1A:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The task that counts and animates.
NONMATCH_FUNC void VSCharacterSelect__Main2(void)
{
#ifdef NON_MATCHING
    VSCharacterSelect *work = VSLobbyMenu__sVars.characterSelect;

    work->timer++;
    if ((work->flags & DRAW_FLAG_ANIMATE) != 0)
        VSCharacterSelect__Animate(work);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =VSLobbyMenu__sVars
	ldr r0, [r0, #4]
	ldr r1, [r0, #0x10]
	add r1, r1, #1
	str r1, [r0, #0x10]
	ldrh r2, [r0, #0x14]
	mov r1, #1
	tst r1, r2
	beq _02162C38
	bl VSCharacterSelect__Animate
_02162C38:
	pop {r3, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The task that draws.
NONMATCH_FUNC void VSCharacterSelect__Main3(void)
{
#ifdef NON_MATCHING
    VSCharacterSelect *work = VSLobbyMenu__sVars.characterSelect;

    if ((work->flags & (DRAW_FLAG_WINDOW | DRAW_FLAG_SPRITES)) != 0)
        VSCharacterSelect__Draw(work);
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =VSLobbyMenu__sVars
	mov r1, #6
	ldr r0, [r0, #4]
	ldrh r2, [r0, #0x14]
	tst r1, r2
	beq _02162C52
	bl VSCharacterSelect__Draw
_02162C52:
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>
