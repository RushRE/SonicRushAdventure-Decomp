#include <menu/vsState.h>
#include <menu/vsLobbyMenu.h>
#include <menu/stageClear.h>
#include <game/file/archiveFile.h>
#include <game/graphics/paletteQueue.h>
#include <game/graphics/renderCore.h>
#include <game/graphics/sprite.h>
#include <game/graphics/spriteUnknown.h>
#include <game/graphics/tileCanvas.h>
#include <game/graphics/tilePixels.h>
#include <game/save/saveGame.h>
#include <game/system/allocator.h>
#include <game/graphics/vramSystem.h>
#include <game/text/fontAnimator.h>

// --------------------
// CONSTANTS
// --------------------

#define PLAYER_COUNT       2
#define NAME_LENGTH        8  // characters of a player's name drawn, without the terminator
#define NAME_BUFFER_LENGTH 12 // the stack copy of VSState__SetPlayerInfoEx

// files of the screen
#define LANGUAGE_DEFAULT 1 // English

#define PLATE_X         0x18 // of both players' plates
#define PLATE_Y_FIRST   0x3C
#define PLATE_Y_SECOND  0x6E
#define PLATE_X_OUTSIDE 0x118 // off the screen, to the right

#define TWEEN_TIME  0x10 // frames a plate takes to slide
#define TWEEN_DELAY 8    // frames the second one waits
#define TWEEN_CURVE FLOAT_TO_FX32(1.0)

// the tab under a plate
#define TAB_OFFSET_X 0xC0
#define TAB_OFFSET_Y 0x1A
#define TAB_SLIDE    FLOAT_TO_FX32(14.0) // how far it comes out
#define TAB_SPEED    FLOAT_TO_FX32(0.5)

// inside the tab, from its position
#define TAB_PICTURE_X (-8)
#define TAB_LABEL_X   (-0x2A)
#define TAB_TEXT_X    (-0xB2)
#define TAB_TEXT_Y    (-8)

// the number of the player on its plate
#define PLAYER_NUMBER_OFFSET 8

// the names and scores, a canvas of text over the plates
#define CANVAS_X       4 // tiles
#define CANVAS_Y       8
#define CANVAS_WIDTH   0x18
#define CANVAS_HEIGHT  0xB
#define CANVAS_PIXELS  0x2100 // bytes
#define CANVAS_RIGHT   0x17
#define TILE_PIXELS    8
#define PALETTE_BYTES  0x20 // of a row of 16 colors
#define NAME_X         0x18 // pixels of the canvas
#define SCORE_X        0xB8
#define ROW_FIRST      4
#define ROW_SECOND     0x36
#define SCORE_SPACING  8 // of its digits

// --------------------
// STRUCTS
// --------------------

typedef struct VSStatePlayer_
{
    s16 x;
    s16 y;
    AnimatorSprite plate;
    AnimatorSprite label;   // of the choice in the tab
    AnimatorSprite picture; // the choice in the tab
    AnimatorSprite text;    // the tab's message
    AnimatorSprite number;  // 1P or 2P, only without VSSTATE_FLAG_NO_NUMBERS
    AnimatorSprite tab;
    char16 name[NAME_LENGTH + 1];
    u32 status; // VSStateStatus
    BOOL marked;
    u32 score;
    fx32 slide; // of the tab, downwards
} VSStatePlayer;

typedef struct VSState_
{
    BOOL active; // the sprites are made
    u32 flags;
    BOOL useEngineB;
    u8 oamPriority;
    u8 oamOrder;
    u32 unused10;
    void *archive;
    void *sprPlate;       // "/dmcmn_ter_mt.bac"
    void *sprState;       // "/dmwl_state.bac"
    void *sprStateText;   // the same in the console's language
    AnimatorSprite plate; // drawn once for each player
    AnimatorSprite mark;  // over the plate of a player that is marked
    VSStatePlayer players[PLAYER_COUNT];
    FontFile *font;
    TileCanvas canvas;
    void *pixels; // of the canvas; NULL until VSState__InitText
    VSStateCallback callback;
    void *callbackContext;
} VSState;

// --------------------
// VARIABLES
// --------------------

static char aNarcDmvsUinfoN[] = "/narc/dmvs_uinfo.narc";
static char aDmcmnTerMtBac[]  = "/dmcmn_ter_mt.bac";
static char aDmwlStateBac[]   = "/dmwl_state.bac";
static char16 sNameFormat[]   = { '%', 's', 0 };
static char16 sScoreFormat[]  = { '%', 'd', 0 };

// by OSLanguage (src/menu/vsCharacterSelectMenu.c)
extern const char *VSState__StateSpriteFiles[];

// --------------------
// FUNCTION DECLS
// --------------------

static void VSState__ReleaseAnimators(VSState *work);
static BOOL VSState__HasText(VSState *work);
static void VSState__OpenTweenCallback(TweenTaskEvent event, TweenTask *tween, void *arg);
static void VSState__CloseTweenCallback(TweenTaskEvent event, TweenTask *tween, void *arg);

// --------------------
// FUNCTIONS
// --------------------

#include <nitro/code16.h>
// Makes the work of the players' plates, empty. Local and online versus.
NONMATCH_FUNC void VSState__AllocAssets(u32 flags)
{
#ifdef NON_MATCHING
    VSLobbyMenu__sVars.state = HeapAllocHead(HEAP_SYSTEM, sizeof(VSState));
    MI_CpuClear16(VSLobbyMenu__sVars.state, sizeof(VSState));
#else
    // clang-format off
	push {r3, lr}
	ldr r0, =0x0000062C
	bl _AllocHeadHEAP_SYSTEM
	mov r1, r0
	ldr r0, =VSLobbyMenu__sVars
	ldr r2, =0x0000062C
	str r1, [r0]
	mov r0, #0
	bl MIi_CpuClear16
	pop {r3, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Loads the plates' files; the engine and the OAM order of their sprites are kept. Local and online versus.
NONMATCH_FUNC void VSState__LoadAssets(u32 flags, u32 useEngineB, u32 oamPriority, u32 oamOrder)
{
#ifdef NON_MATCHING
    VSState *work = VSLobbyMenu__sVars.state;
    u32 language;

    work->flags       = flags;
    work->useEngineB  = useEngineB;
    work->oamPriority = oamPriority;
    work->oamOrder    = oamOrder;

    if ((work->flags & VSSTATE_FLAG_USE_SYSTEM_HEAP) != 0)
        work->archive = ArchiveFile__Load(aNarcDmvsUinfoN, ARCHIVEFILE_ID_NONE, ARCHIVEFILE_AUTO_ALLOC_HEAD_SYSTEM, ARCHIVEFILE_FLAG_NONE, NULL);
    else
        work->archive = ArchiveFile__Load(aNarcDmvsUinfoN, ARCHIVEFILE_ID_NONE, ARCHIVEFILE_AUTO_ALLOC_TAIL_USER, ARCHIVEFILE_FLAG_NONE, NULL);

    switch (*RenderCore_GetLanguagePtr())
    {
        case OS_LANGUAGE_JAPANESE:
        case OS_LANGUAGE_ENGLISH:
        case OS_LANGUAGE_FRENCH:
        case OS_LANGUAGE_GERMAN:
        case OS_LANGUAGE_ITALIAN:
        case OS_LANGUAGE_SPANISH:
            language = *RenderCore_GetLanguagePtr();
            break;

        default:
            language = LANGUAGE_DEFAULT;
            break;
    }

    StageClear__LoadFiles(work->archive, &work->sprPlate, aDmcmnTerMtBac, &work->sprState, aDmwlStateBac, &work->sprStateText, VSState__StateSpriteFiles[language],
                          NULL);
#else
    // clang-format off
	push {r4, lr}
	sub sp, #0x10
	ldr r4, =VSLobbyMenu__sVars
	ldr r4, [r4, #0]
	str r0, [r4, #4]
	str r1, [r4, #8]
	strb r2, [r4, #0xc]
	strb r3, [r4, #0xd]
	mov r0, #1
	ldr r1, [r4, #4]
	lsl r0, r0, #0x1e
	tst r0, r1
	beq _02162CA2
	mov r3, #0
	ldr r0, =aNarcDmvsUinfoN
	sub r1, r3, #1
	sub r2, r3, #2
	str r3, [sp]
	bl ArchiveFile__Load
	b _02162CB0
_02162CA2:
	mov r3, #0
	sub r1, r3, #1
	ldr r0, =aNarcDmvsUinfoN
	mov r2, r1
	str r3, [sp]
	bl ArchiveFile__Load
_02162CB0:
	str r0, [r4, #0x14]
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	cmp r0, #5
	bhi _02162CDC
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02162CC8:
	.hword _02162CD4 - _02162CC8 - 2
	.hword _02162CD4 - _02162CC8 - 2
	.hword _02162CD4 - _02162CC8 - 2
	.hword _02162CD4 - _02162CC8 - 2
	.hword _02162CD4 - _02162CC8 - 2
	.hword _02162CD4 - _02162CC8 - 2
_02162CD4:
	bl RenderCore_GetLanguagePtr
	ldrb r1, [r0, #0]
	b _02162CDE
_02162CDC:
	mov r1, #1
_02162CDE:
	ldr r0, =aDmwlStateBac
	lsl r1, r1, #2
	str r0, [sp]
	mov r0, r4
	add r0, #0x20
	str r0, [sp, #4]
	ldr r0, =0x0217EBEC
	ldr r2, =aDmcmnTerMtBac
	ldr r0, [r0, r1]
	mov r1, r4
	str r0, [sp, #8]
	mov r0, #0
	str r0, [sp, #0xc]
	ldr r0, [r4, #0x14]
	add r4, #0x1c
	add r1, #0x18
	mov r3, r4
	bl StageClear__LoadFiles
	add sp, #0x10
	pop {r4, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Frees the text's canvas, the files and the work. Local and online versus.
NONMATCH_FUNC void VSState__ReleaseAssets(void)
{
#ifdef NON_MATCHING
    VSState *work = VSLobbyMenu__sVars.state;

    if (VSState__HasText(work))
    {
        TileCanvas__Release(&work->canvas);
        HeapFree(HEAP_SYSTEM, work->pixels);
        work->pixels = NULL;
    }

    if ((work->flags & VSSTATE_FLAG_USE_SYSTEM_HEAP) != 0)
        HeapFree(HEAP_SYSTEM, work->archive);
    else
        HeapFree(HEAP_USER, work->archive);
    work->archive = NULL;

    HeapFree(HEAP_SYSTEM, VSLobbyMenu__sVars.state);
    VSLobbyMenu__sVars.state = NULL;
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSLobbyMenu__sVars
	ldr r4, [r0, #0]
	mov r0, r4
	bl VSState__HasText
	cmp r0, #0
	beq _02162D48
	mov r0, #0x5f
	lsl r0, r0, #4
	add r0, r4, r0
	bl TileCanvas__Release
	mov r0, #0x62
	lsl r0, r0, #4
	ldr r0, [r4, r0]
	bl _FreeHEAP_SYSTEM
	mov r0, #0x62
	mov r1, #0
	lsl r0, r0, #4
	str r1, [r4, r0]
_02162D48:
	mov r0, #1
	ldr r1, [r4, #4]
	lsl r0, r0, #0x1e
	tst r0, r1
	ldr r0, [r4, #0x14]
	beq _02162D5A
	bl _FreeHEAP_SYSTEM
	b _02162D5E
_02162D5A:
	bl _FreeHEAP_USER
_02162D5E:
	mov r0, #0
	str r0, [r4, #0x14]
	ldr r0, =VSLobbyMenu__sVars
	ldr r0, [r0, #0]
	bl _FreeHEAP_SYSTEM
	ldr r0, =VSLobbyMenu__sVars
	mov r1, #0
	str r1, [r0]
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Makes the sprites and, unless VSSTATE_FLAG_NO_OPEN_ANIM, slides the two plates in from the right, one after the
// other. Local and online versus.
NONMATCH_FUNC void VSState__InitSprites(u32 flags)
{
#ifdef NON_MATCHING
    VSState *work = VSLobbyMenu__sVars.state;
    VSStatePlayer *player;
    u32 size;
    u32 i;

    work->flags  = flags | (work->flags & VSSTATE_FLAG_USE_SYSTEM_HEAP);
    work->active = TRUE;

    size = SpriteUnknown__GetSpriteSizeFromAnim(work->sprPlate, work->useEngineB, 0);
    SpriteUnknown__InitAnimator(&work->plate, work->sprPlate, 0, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK, work->useEngineB, size, PALETTE_ROW_0, work->oamPriority,
                                (u8)(work->oamOrder + 1));
    AnimatorSprite__ProcessAnimation(&work->plate, NULL, NULL);
    work->plate.flags |= ANIMATOR_FLAG_DISABLE_SPRITE_PARTS;

    size = SpriteUnknown__GetSpriteSizeFromAnim(work->sprPlate, work->useEngineB, 6);
    SpriteUnknown__InitAnimator(&work->mark, work->sprPlate, 6, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK, work->useEngineB, size, PALETTE_ROW_0, SPRITE_PRIORITY_0,
                                work->oamOrder);
    AnimatorSprite__ProcessAnimation(&work->mark, NULL, NULL);
    work->mark.flags |= ANIMATOR_FLAG_DISABLE_SPRITE_PARTS;

    size = SpriteUnknown__GetSpriteSizeFromAnimRange(work->sprPlate, work->useEngineB, 1, 2);
    for (i = 0; i < PLAYER_COUNT; i++)
    {
        SpriteUnknown__InitAnimator(&work->players[i].plate, work->sprPlate, 1, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK, work->useEngineB, size, (u8)i,
                                    work->oamPriority, (u8)(work->oamOrder + 3));
        AnimatorSprite__ProcessAnimation(&work->players[i].plate, NULL, NULL);
        work->players[i].plate.flags |= ANIMATOR_FLAG_DISABLE_SPRITE_PARTS;
    }

    size = SpriteUnknown__GetSpriteSizeFromAnimRange(work->sprState, work->useEngineB, 4, 12);
    for (player = &work->players[0]; player != &work->players[PLAYER_COUNT]; player++)
    {
        SpriteUnknown__InitAnimator(&player->label, work->sprState, 4, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK, work->useEngineB, size, PALETTE_ROW_2,
                                    work->oamPriority, (u8)(work->oamOrder + 2));
    }

    size = SpriteUnknown__GetSpriteSizeFromAnimRange(work->sprState, work->useEngineB, 2, 3);
    for (player = &work->players[0]; player != &work->players[PLAYER_COUNT]; player++)
    {
        SpriteUnknown__InitAnimator(&player->picture, work->sprState, 2, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK, work->useEngineB, size, PALETTE_ROW_2,
                                    work->oamPriority, (u8)(work->oamOrder + 2));
    }

    size = SpriteUnknown__GetSpriteSize(work->sprStateText, work->useEngineB);
    for (player = &work->players[0]; player != &work->players[PLAYER_COUNT]; player++)
    {
        SpriteUnknown__InitAnimator(&player->text, work->sprStateText, 0, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK, work->useEngineB, size, PALETTE_ROW_2,
                                    work->oamPriority, (u8)(work->oamOrder + 2));
    }

    if ((work->flags & VSSTATE_FLAG_NO_NUMBERS) == 0)
    {
        size = SpriteUnknown__GetSpriteSizeFromAnim(work->sprState, work->useEngineB, 36);
        SpriteUnknown__InitAnimator(&work->players[0].number, work->sprState, 36, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK, work->useEngineB, size, PALETTE_ROW_3,
                                    work->oamPriority, work->oamOrder);
        AnimatorSprite__ProcessAnimation(&work->players[0].number, NULL, NULL);
        work->players[0].number.flags |= ANIMATOR_FLAG_DISABLE_SPRITE_PARTS;

        size = SpriteUnknown__GetSpriteSizeFromAnim(work->sprState, work->useEngineB, 37);
        SpriteUnknown__InitAnimator(&work->players[1].number, work->sprState, 37, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK, work->useEngineB, size, PALETTE_ROW_3,
                                    work->oamPriority, work->oamOrder);
        AnimatorSprite__ProcessAnimation(&work->players[1].number, NULL, NULL);
        work->players[1].number.flags |= ANIMATOR_FLAG_DISABLE_SPRITE_PARTS;
    }

    size = SpriteUnknown__GetSpriteSizeFromAnimRange(work->sprState, work->useEngineB, 0, 1);
    for (player = &work->players[0]; player != &work->players[PLAYER_COUNT]; player++)
    {
        SpriteUnknown__InitAnimator(&player->tab, work->sprState, 0, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_DISABLE_LOOPING, work->useEngineB, size,
                                    PALETTE_ROW_2, work->oamPriority, (u8)(work->oamOrder + 2));
    }

    work->players[0].x = PLATE_X;
    work->players[0].y = PLATE_Y_FIRST;
    work->players[1].x = PLATE_X;
    work->players[1].y = PLATE_Y_SECOND;

    if ((work->flags & VSSTATE_FLAG_NO_OPEN_ANIM) == 0)
    {
        work->players[0].x = PLATE_X_OUTSIDE;
        CreateTweenTask(&work->players[0].x, TWEENTASK_VALUE_SHORT, PLATE_X_OUTSIDE, PLATE_X, 0, TWEEN_TIME, TweenValue, TWEEN_CURVE, NULL, NULL, 0, 0, 0);

        work->players[1].x = PLATE_X_OUTSIDE;
        CreateTweenTask(&work->players[1].x, TWEENTASK_VALUE_SHORT, PLATE_X_OUTSIDE, PLATE_X, TWEEN_DELAY, TWEEN_TIME, TweenValue, TWEEN_CURVE,
                        VSState__OpenTweenCallback, work, 0, 0, 0);

        if (work->callback != NULL)
            work->callback(VSSTATE_EVENT_OPEN_STARTED, work, work->callbackContext);
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x38
	ldr r1, =VSLobbyMenu__sVars
	ldr r4, [r1, #0]
	mov r1, #1
	ldr r2, [r4, #4]
	lsl r1, r1, #0x1e
	and r1, r2
	orr r0, r1
	str r0, [r4, #4]
	mov r0, #1
	mov r6, r4
	str r0, [r4]
	add r6, #0x14
	mov r5, r4
	ldr r0, [r6, #4]
	ldr r1, [r4, #8]
	mov r2, #0
	add r5, #0x24
	bl SpriteUnknown__GetSpriteSizeFromAnim
	ldr r1, [r4, #8]
	mov r2, #0
	str r1, [sp]
	str r0, [sp, #4]
	str r2, [sp, #8]
	ldrb r0, [r4, #0xc]
	mov r3, #2
	lsl r3, r3, #0xa
	str r0, [sp, #0xc]
	ldrb r0, [r4, #0xd]
	add r0, r0, #1
	lsl r0, r0, #0x18
	lsr r0, r0, #0x18
	str r0, [sp, #0x10]
	ldr r1, [r6, #4]
	mov r0, r5
	bl SpriteUnknown__InitAnimator
	mov r1, #0
	mov r0, r5
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r6, r4
	ldr r1, [r5, #0x3c]
	mov r0, #8
	orr r0, r1
	str r0, [r5, #0x3c]
	mov r5, r4
	add r5, #0x14
	ldr r0, [r5, #4]
	ldr r1, [r4, #8]
	mov r2, #6
	add r6, #0x88
	bl SpriteUnknown__GetSpriteSizeFromAnim
	ldr r1, [r4, #8]
	mov r3, #2
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #0
	str r0, [sp, #8]
	str r0, [sp, #0xc]
	ldrb r0, [r4, #0xd]
	mov r2, #6
	lsl r3, r3, #0xa
	str r0, [sp, #0x10]
	ldr r1, [r5, #4]
	mov r0, r6
	bl SpriteUnknown__InitAnimator
	mov r1, #0
	mov r0, r6
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r1, [r6, #0x3c]
	mov r0, #8
	orr r0, r1
	str r0, [r6, #0x3c]
	ldr r0, [r5, #4]
	ldr r1, [r4, #8]
	mov r2, #1
	mov r3, #2
	bl SpriteUnknown__GetSpriteSizeFromAnimRange
	mov r6, r4
	str r0, [sp, #0x24]
	mov r7, #0
	add r6, #0xec
_02162E2E:
	ldr r0, [r4, #8]
	mov r2, #1
	str r0, [sp]
	ldr r0, [sp, #0x24]
	lsl r3, r2, #0xb
	str r0, [sp, #4]
	lsl r0, r7, #0x18
	lsr r0, r0, #0x18
	str r0, [sp, #8]
	ldrb r0, [r4, #0xc]
	str r0, [sp, #0xc]
	ldrb r0, [r4, #0xd]
	add r0, r0, #3
	lsl r0, r0, #0x18
	lsr r0, r0, #0x18
	str r0, [sp, #0x10]
	ldr r1, [r5, #4]
	add r0, r6, #4
	bl SpriteUnknown__InitAnimator
	mov r1, #0
	add r0, r6, #4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r1, [r6, #0x40]
	mov r0, #8
	orr r0, r1
	str r0, [r6, #0x40]
	mov r0, #0xa
	lsl r0, r0, #6
	add r7, r7, #1
	add r6, r6, r0
	cmp r7, #2
	blo _02162E2E
	ldr r0, [r5, #8]
	ldr r1, [r4, #8]
	mov r2, #4
	mov r3, #0xc
	bl SpriteUnknown__GetSpriteSizeFromAnimRange
	str r0, [sp, #0x28]
	ldr r0, =0x000005EC
	mov r6, r4
	add r6, #0xec
	add r0, r4, r0
	cmp r6, r0
	beq _02162EC4
	ldr r0, =0x000005EC
	add r7, r4, r0
_02162E92:
	ldr r0, [r4, #8]
	mov r2, #4
	str r0, [sp]
	ldr r0, [sp, #0x28]
	lsl r3, r2, #9
	str r0, [sp, #4]
	mov r0, #2
	str r0, [sp, #8]
	ldrb r0, [r4, #0xc]
	str r0, [sp, #0xc]
	ldrb r0, [r4, #0xd]
	add r0, r0, #2
	lsl r0, r0, #0x18
	lsr r0, r0, #0x18
	str r0, [sp, #0x10]
	mov r0, r6
	ldr r1, [r5, #8]
	add r0, #0x68
	bl SpriteUnknown__InitAnimator
	mov r0, #0xa
	lsl r0, r0, #6
	add r6, r6, r0
	cmp r6, r7
	bne _02162E92
_02162EC4:
	ldr r0, [r5, #8]
	ldr r1, [r4, #8]
	mov r2, #2
	mov r3, #3
	bl SpriteUnknown__GetSpriteSizeFromAnimRange
	str r0, [sp, #0x2c]
	ldr r0, =0x000005EC
	mov r6, r4
	add r6, #0xec
	add r0, r4, r0
	cmp r6, r0
	beq _02162F14
	ldr r0, =0x000005EC
	add r7, r4, r0
_02162EE2:
	ldr r0, [r4, #8]
	mov r2, #2
	str r0, [sp]
	ldr r0, [sp, #0x2c]
	lsl r3, r2, #0xa
	str r0, [sp, #4]
	mov r0, #2
	str r0, [sp, #8]
	ldrb r0, [r4, #0xc]
	str r0, [sp, #0xc]
	ldrb r0, [r4, #0xd]
	add r0, r0, #2
	lsl r0, r0, #0x18
	lsr r0, r0, #0x18
	str r0, [sp, #0x10]
	mov r0, r6
	ldr r1, [r5, #8]
	add r0, #0xcc
	bl SpriteUnknown__InitAnimator
	mov r0, #0xa
	lsl r0, r0, #6
	add r6, r6, r0
	cmp r6, r7
	bne _02162EE2
_02162F14:
	ldr r0, [r5, #0xc]
	ldr r1, [r4, #8]
	bl SpriteUnknown__GetSpriteSize
	str r0, [sp, #0x30]
	ldr r0, =0x000005EC
	mov r6, r4
	add r6, #0xec
	add r0, r4, r0
	cmp r6, r0
	beq _02162F64
	ldr r0, =0x000005EC
	add r7, r4, r0
_02162F2E:
	ldr r0, [r4, #8]
	mov r3, #2
	str r0, [sp]
	ldr r0, [sp, #0x30]
	mov r2, #0
	str r0, [sp, #4]
	mov r0, #2
	str r0, [sp, #8]
	ldrb r0, [r4, #0xc]
	lsl r3, r3, #0xa
	str r0, [sp, #0xc]
	ldrb r0, [r4, #0xd]
	add r0, r0, #2
	lsl r0, r0, #0x18
	lsr r0, r0, #0x18
	str r0, [sp, #0x10]
	mov r0, #0x13
	lsl r0, r0, #4
	ldr r1, [r5, #0xc]
	add r0, r6, r0
	bl SpriteUnknown__InitAnimator
	mov r0, #0xa
	lsl r0, r0, #6
	add r6, r6, r0
	cmp r6, r7
	bne _02162F2E
_02162F64:
	ldr r1, [r4, #4]
	mov r0, #1
	tst r0, r1
	bne _02162FF0
	mov r0, #0xa
	lsl r0, r0, #6
	add r6, r4, r0
	ldr r0, [r5, #8]
	ldr r1, [r4, #8]
	mov r2, #0x24
	bl SpriteUnknown__GetSpriteSizeFromAnim
	ldr r1, [r4, #8]
	mov r3, #2
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #3
	str r0, [sp, #8]
	ldrb r0, [r4, #0xc]
	mov r2, #0x24
	lsl r3, r3, #0xa
	str r0, [sp, #0xc]
	ldrb r0, [r4, #0xd]
	str r0, [sp, #0x10]
	ldr r1, [r5, #8]
	mov r0, r6
	bl SpriteUnknown__InitAnimator
	mov r1, #0
	mov r0, r6
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r1, [r6, #0x3c]
	mov r0, #8
	orr r0, r1
	str r0, [r6, #0x3c]
	mov r0, #5
	lsl r0, r0, #8
	add r6, r4, r0
	ldr r0, [r5, #8]
	ldr r1, [r4, #8]
	mov r2, #0x25
	bl SpriteUnknown__GetSpriteSizeFromAnim
	ldr r1, [r4, #8]
	mov r3, #2
	str r1, [sp]
	str r0, [sp, #4]
	mov r0, #3
	str r0, [sp, #8]
	ldrb r0, [r4, #0xc]
	mov r2, #0x25
	lsl r3, r3, #0xa
	str r0, [sp, #0xc]
	ldrb r0, [r4, #0xd]
	str r0, [sp, #0x10]
	ldr r1, [r5, #8]
	mov r0, r6
	bl SpriteUnknown__InitAnimator
	mov r1, #0
	mov r0, r6
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r1, [r6, #0x3c]
	mov r0, #8
	orr r0, r1
	str r0, [r6, #0x3c]
_02162FF0:
	ldr r0, [r5, #8]
	ldr r1, [r4, #8]
	mov r2, #0
	mov r3, #1
	bl SpriteUnknown__GetSpriteSizeFromAnimRange
	str r0, [sp, #0x34]
	ldr r0, =0x000005EC
	mov r6, r4
	add r6, #0xec
	add r0, r4, r0
	cmp r6, r0
	beq _02163042
	ldr r0, =0x000005EC
	add r7, r4, r0
_0216300E:
	ldr r0, [r4, #8]
	ldr r3, =0x00000804
	str r0, [sp]
	ldr r0, [sp, #0x34]
	mov r2, #0
	str r0, [sp, #4]
	mov r0, #2
	str r0, [sp, #8]
	ldrb r0, [r4, #0xc]
	str r0, [sp, #0xc]
	ldrb r0, [r4, #0xd]
	add r0, r0, #2
	lsl r0, r0, #0x18
	lsr r0, r0, #0x18
	str r0, [sp, #0x10]
	mov r0, #0x7e
	lsl r0, r0, #2
	ldr r1, [r5, #8]
	add r0, r6, r0
	bl SpriteUnknown__InitAnimator
	mov r0, #0xa
	lsl r0, r0, #6
	add r6, r6, r0
	cmp r6, r7
	bne _0216300E
_02163042:
	mov r0, r4
	mov r3, #0x18
	add r0, #0xec
	strh r3, [r0]
	mov r0, r4
	mov r1, #0x3c
	add r0, #0xee
	strh r1, [r0]
	mov r0, #0xdb
	lsl r0, r0, #2
	strh r3, [r4, r0]
	mov r2, #0x6e
	add r0, r0, #2
	strh r2, [r4, r0]
	ldr r0, [r4, #4]
	mov r1, #2
	tst r0, r1
	bne _021630D4
	mov r0, r4
	add r2, #0xaa
	add r0, #0xec
	strh r2, [r0]
	mov r0, #0
	str r0, [sp]
	mov r6, #0x10
	ldr r5, =TweenValue
	str r6, [sp, #4]
	str r5, [sp, #8]
	lsl r5, r6, #8
	str r5, [sp, #0xc]
	str r0, [sp, #0x10]
	str r0, [sp, #0x14]
	str r0, [sp, #0x18]
	str r0, [sp, #0x1c]
	str r0, [sp, #0x20]
	mov r0, r4
	add r0, #0xec
	bl CreateTweenTask
	mov r2, #0x46
	mov r0, #0xdb
	lsl r2, r2, #2
	lsl r0, r0, #2
	strh r2, [r4, r0]
	mov r1, #8
	str r1, [sp]
	mov r3, r6
	str r3, [sp, #4]
	ldr r1, =TweenValue
	add r0, r4, r0
	str r1, [sp, #8]
	mov r1, r5
	str r1, [sp, #0xc]
	ldr r1, =VSState__OpenTweenCallback
	mov r3, #0x18
	str r1, [sp, #0x10]
	str r4, [sp, #0x14]
	mov r1, #0
	str r1, [sp, #0x18]
	str r1, [sp, #0x1c]
	str r1, [sp, #0x20]
	mov r1, #2
	bl CreateTweenTask
	ldr r2, =0x00000624
	ldr r3, [r4, r2]
	cmp r3, #0
	beq _021630D4
	add r2, r2, #4
	ldr r2, [r4, r2]
	mov r0, #0
	mov r1, r4
	blx r3
_021630D4:
	add sp, #0x38
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Takes the plates away: they slide out to the right, or at once with VSSTATE_FLAG_NO_CLOSE_ANIM; the text is hidden
// as they start. Local and online versus.
NONMATCH_FUNC void VSState__Close(u32 flags)
{
#ifdef NON_MATCHING
    VSState *work = VSLobbyMenu__sVars.state;
    VSStatePlayer *player;

    work->flags = flags | (work->flags & VSSTATE_FLAG_USE_SYSTEM_HEAP);
    if (VSState__NotLoaded())
        return;

    for (player = &work->players[0]; player != &work->players[PLAYER_COUNT]; player++)
    {
        player->status = VSSTATE_STATUS_HIDDEN;
    }

    if ((work->flags & VSSTATE_FLAG_NO_CLOSE_ANIM) == 0)
    {
        work->players[0].x = PLATE_X;
        CreateTweenTask(&work->players[0].x, TWEENTASK_VALUE_SHORT, PLATE_X, PLATE_X_OUTSIDE, 0, TWEEN_TIME, TweenValue, -TWEEN_CURVE, NULL, NULL, 0, 0, 0);

        work->players[1].x = PLATE_X_OUTSIDE; // the original sets the end here, the tween writes the start over it
        CreateTweenTask(&work->players[1].x, TWEENTASK_VALUE_SHORT, PLATE_X, PLATE_X_OUTSIDE, TWEEN_DELAY, TWEEN_TIME, TweenValue, -TWEEN_CURVE,
                        VSState__CloseTweenCallback, work, 0, 0, 0);

        if (work->callback != NULL)
            work->callback(VSSTATE_EVENT_CLOSE_STARTED, work, work->callbackContext);

        if (VSState__HasText(work))
        {
            switch (work->useEngineB)
            {
                case FALSE:
                    GX_SetVisiblePlane(GX_GetVisiblePlane() & ~(1 << work->canvas.bgID));
                    break;

                case TRUE:
                    GXS_SetVisiblePlane(GXS_GetVisiblePlane() & ~(1 << work->canvas.bgID));
                    break;
            }
        }
    }
    else
    {
        VSState__ReleaseAnimators(work);
    }
#else
    // clang-format off
	push {r4, r5, lr}
	sub sp, #0x24
	ldr r1, =VSLobbyMenu__sVars
	ldr r4, [r1, #0]
	mov r1, #1
	ldr r2, [r4, #4]
	lsl r1, r1, #0x1e
	and r1, r2
	orr r0, r1
	str r0, [r4, #4]
	mov r0, r4
	bl VSState__NotLoaded
	cmp r0, #0
	beq _02163110
	b _02163222
_02163110:
	ldr r1, =0x000005EC
	mov r0, r4
	add r0, #0xec
	add r1, r4, r1
	cmp r0, r1
	beq _02163132
	ldr r1, =0x000005EC
	mov r5, #0
	add r3, r4, r1
	mov r1, #0x27
	lsl r1, r1, #4
	mov r2, r1
	add r2, #0x10
_0216312A:
	str r5, [r0, r1]
	add r0, r0, r2
	cmp r0, r3
	bne _0216312A
_02163132:
	ldr r1, [r4, #4]
	mov r0, #4
	tst r0, r1
	bne _0216321C
	mov r0, r4
	mov r2, #0x18
	add r0, #0xec
	strh r2, [r0]
	mov r1, #0
	str r1, [sp]
	mov r0, #0x10
	str r0, [sp, #4]
	ldr r0, =TweenValue
	mov r3, #0x46
	str r0, [sp, #8]
	ldr r0, =0xFFFFF000
	lsl r3, r3, #2
	str r0, [sp, #0xc]
	str r1, [sp, #0x10]
	str r1, [sp, #0x14]
	str r1, [sp, #0x18]
	str r1, [sp, #0x1c]
	mov r0, r4
	str r1, [sp, #0x20]
	add r0, #0xec
	mov r1, #2
	bl CreateTweenTask
	mov r3, #0x46
	mov r0, #0xdb
	lsl r3, r3, #2
	lsl r0, r0, #2
	strh r3, [r4, r0]
	mov r1, #8
	str r1, [sp]
	mov r1, #0x10
	str r1, [sp, #4]
	ldr r1, =TweenValue
	add r0, r4, r0
	str r1, [sp, #8]
	ldr r1, =0xFFFFF000
	mov r2, #0x18
	str r1, [sp, #0xc]
	ldr r1, =VSState__CloseTweenCallback
	str r1, [sp, #0x10]
	str r4, [sp, #0x14]
	mov r1, #0
	str r1, [sp, #0x18]
	str r1, [sp, #0x1c]
	str r1, [sp, #0x20]
	mov r1, #2
	bl CreateTweenTask
	ldr r2, =0x00000624
	ldr r3, [r4, r2]
	cmp r3, #0
	beq _021631AE
	add r2, r2, #4
	ldr r2, [r4, r2]
	mov r0, #2
	mov r1, r4
	blx r3
_021631AE:
	mov r0, r4
	bl VSState__HasText
	cmp r0, #0
	beq _02163222
	ldr r0, [r4, #8]
	cmp r0, #0
	beq _021631C6
	cmp r0, #1
	beq _021631F2
	add sp, #0x24
	pop {r4, r5, pc}
_021631C6:
	mov r1, #1
	lsl r1, r1, #0x1a
	ldr r2, [r1, #0]
	mov r0, #0x1f
	lsl r0, r0, #8
	and r0, r2
	lsr r2, r0, #8
	ldr r3, [r1, #0]
	ldr r0, =0xFFFFE0FF
	mov r5, #1
	and r0, r3
	mov r3, #6
	lsl r3, r3, #8
	ldrh r3, [r4, r3]
	mov r4, r5
	add sp, #0x24
	lsl r4, r3
	bic r2, r4
	lsl r2, r2, #8
	orr r0, r2
	str r0, [r1]
	pop {r4, r5, pc}
_021631F2:
	ldr r1, =0x04001000
	mov r0, #0x1f
	ldr r2, [r1, #0]
	lsl r0, r0, #8
	and r0, r2
	lsr r2, r0, #8
	ldr r3, [r1, #0]
	ldr r0, =0xFFFFE0FF
	mov r5, #1
	and r0, r3
	mov r3, #6
	lsl r3, r3, #8
	ldrh r3, [r4, r3]
	mov r4, r5
	add sp, #0x24
	lsl r4, r3
	bic r2, r4
	lsl r2, r2, #8
	orr r0, r2
	str r0, [r1]
	pop {r4, r5, pc}
_0216321C:
	mov r0, r4
	bl VSState__ReleaseAnimators
_02163222:
	add sp, #0x24
	pop {r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Whether there are no plates on screen. Local and online versus.
NONMATCH_FUNC BOOL VSState__NotLoaded(void)
{
#ifdef NON_MATCHING
    VSState *work = VSLobbyMenu__sVars.state;

    if (!work->active)
        return TRUE;

    return FALSE;
#else
    // clang-format off
	ldr r0, =VSLobbyMenu__sVars
	ldr r0, [r0, #0]
	ldr r0, [r0, #0]
	cmp r0, #0
	bne _02163256
	mov r0, #1
	bx lr
_02163256:
	mov r0, #0
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Moves the sprites on a frame and the tabs out or back in. Local and online versus.
NONMATCH_FUNC void VSState__ProcessAnimations(void)
{
#ifdef NON_MATCHING
    VSState *work = VSLobbyMenu__sVars.state;
    VSStatePlayer *player;

    if (VSState__NotLoaded())
        return;

    for (player = &work->players[0]; player != &work->players[PLAYER_COUNT]; player++)
    {
        // the plate and the mark are of both: they move twice each frame
        AnimatorSprite__ProcessAnimation(&work->plate, NULL, NULL);
        AnimatorSprite__ProcessAnimation(&work->mark, NULL, NULL);
        if ((work->flags & VSSTATE_FLAG_NO_NUMBERS) == 0)
            AnimatorSprite__ProcessAnimation(&player->number, NULL, NULL);

        switch (player->status)
        {
            case VSSTATE_STATUS_HIDDEN:
                if (player->slide > 0)
                {
                    player->slide -= TAB_SPEED;
                    if (player->slide < 0)
                        player->slide = 0;
                }
                continue;

            case VSSTATE_STATUS_CHOICE_14:
            case VSSTATE_STATUS_CHOICE_BY_16:
            case VSSTATE_STATUS_CHOICE_2:
            case VSSTATE_STATUS_CHOICE_3:
            case VSSTATE_STATUS_CHOICE_BY_25:
                AnimatorSprite__ProcessAnimation(&player->picture, NULL, NULL);
                AnimatorSprite__ProcessAnimation(&player->label, NULL, NULL);
                break;

            default:
                AnimatorSprite__ProcessAnimation(&player->text, NULL, NULL);
                break;
        }

        AnimatorSprite__ProcessAnimation(&player->plate, NULL, NULL);
        AnimatorSprite__ProcessAnimation(&player->tab, NULL, NULL);
        if (player->slide < TAB_SLIDE)
        {
            player->slide += TAB_SPEED;
            if (player->slide > TAB_SLIDE)
                player->slide = TAB_SLIDE;
        }
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	ldr r0, =VSLobbyMenu__sVars
	ldr r5, [r0, #0]
	bl VSState__NotLoaded
	cmp r0, #0
	beq _02163270
	b _0216338E
_02163270:
	ldr r0, =0x000005EC
	mov r4, r5
	add r4, #0xec
	add r6, r5, r0
	cmp r4, r6
	bne _0216327E
	b _0216338E
_0216327E:
	mov r0, r5
	mov r7, r5
	str r0, [sp]
	add r0, #0x88
	add r7, #0x24
	str r0, [sp]
_0216328A:
	mov r1, #0
	mov r0, r7
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r1, #0
	ldr r0, [sp]
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	ldr r1, [r5, #4]
	mov r0, #1
	tst r0, r1
	bne _021632B4
	mov r0, #0x65
	lsl r0, r0, #2
	mov r1, #0
	add r0, r4, r0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
_021632B4:
	mov r0, #0x27
	lsl r0, r0, #4
	ldr r0, [r4, r0]
	cmp r0, #0xc
	bhi _0216332A
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_021632CA:
	.hword _021632E4 - _021632CA - 2
	.hword _0216332A - _021632CA - 2
	.hword _0216332A - _021632CA - 2
	.hword _0216332A - _021632CA - 2
	.hword _0216332A - _021632CA - 2
	.hword _0216332A - _021632CA - 2
	.hword _0216332A - _021632CA - 2
	.hword _02163310 - _021632CA - 2
	.hword _02163310 - _021632CA - 2
	.hword _02163310 - _021632CA - 2
	.hword _02163310 - _021632CA - 2
	.hword _0216332A - _021632CA - 2
	.hword _02163310 - _021632CA - 2
_021632E4:
	mov r0, #0x9f
	lsl r0, r0, #2
	ldr r0, [r4, r0]
	cmp r0, #0
	ble _02163382
	mov r0, #0x9f
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	mov r0, #2
	lsl r0, r0, #0xa
	sub r1, r1, r0
	mov r0, #0x9f
	lsl r0, r0, #2
	str r1, [r4, r0]
	ldr r0, [r4, r0]
	cmp r0, #0
	bge _02163382
	mov r0, #0x9f
	mov r1, #0
	lsl r0, r0, #2
	str r1, [r4, r0]
	b _02163382
_02163310:
	mov r0, r4
	mov r1, #0
	add r0, #0xcc
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, r4
	mov r1, #0
	add r0, #0x68
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	b _02163338
_0216332A:
	mov r0, #0x13
	lsl r0, r0, #4
	mov r1, #0
	add r0, r4, r0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
_02163338:
	mov r1, #0
	add r0, r4, #4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0x7e
	lsl r0, r0, #2
	mov r1, #0
	add r0, r4, r0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, #0x9f
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	mov r0, #0xe
	lsl r0, r0, #0xc
	cmp r1, r0
	bge _02163382
	mov r0, #0x9f
	lsl r0, r0, #2
	ldr r1, [r4, r0]
	mov r0, #2
	lsl r0, r0, #0xa
	add r1, r1, r0
	mov r0, #0x9f
	lsl r0, r0, #2
	str r1, [r4, r0]
	ldr r1, [r4, r0]
	mov r0, #0xe
	lsl r0, r0, #0xc
	cmp r1, r0
	ble _02163382
	mov r1, r0
	mov r0, #0x9f
	lsl r0, r0, #2
	str r1, [r4, r0]
_02163382:
	mov r0, #0xa
	lsl r0, r0, #6
	add r4, r4, r0
	cmp r4, r6
	beq _0216338E
	b _0216328A
_0216338E:
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws the two plates and their tabs. Local and online versus.
NONMATCH_FUNC void VSState__Draw(void)
{
#ifdef NON_MATCHING
    VSState *work = VSLobbyMenu__sVars.state;
    VSStatePlayer *player;

    if (VSState__NotLoaded())
        return;

    for (player = &work->players[0]; player != &work->players[PLAYER_COUNT]; player++)
    {
        work->plate.pos.x = player->x;
        work->plate.pos.y = player->y;
        AnimatorSprite__DrawFrame(&work->plate);

        if (player->marked)
        {
            work->mark.pos.x = player->x;
            work->mark.pos.y = player->y;
            AnimatorSprite__DrawFrame(&work->mark);
        }

        if ((work->flags & VSSTATE_FLAG_NO_NUMBERS) == 0)
        {
            player->number.pos.x = work->plate.pos.x + PLAYER_NUMBER_OFFSET;
            player->number.pos.y = work->plate.pos.y + PLAYER_NUMBER_OFFSET;
            AnimatorSprite__DrawFrame(&player->number);
        }

        if (player->status != VSSTATE_STATUS_HIDDEN || player->slide > 0)
        {
            player->plate.pos.x = player->x + TAB_OFFSET_X;
            player->plate.pos.y = player->y + (player->slide >> FX32_SHIFT) + TAB_OFFSET_Y;
            AnimatorSprite__DrawFrame(&player->plate);

            switch (player->status)
            {
                case VSSTATE_STATUS_HIDDEN:
                    continue;

                case VSSTATE_STATUS_CHOICE_14:
                case VSSTATE_STATUS_CHOICE_BY_16:
                case VSSTATE_STATUS_CHOICE_2:
                case VSSTATE_STATUS_CHOICE_3:
                case VSSTATE_STATUS_CHOICE_BY_25:
                    player->picture.pos.x = player->plate.pos.x + TAB_PICTURE_X;
                    player->picture.pos.y = player->plate.pos.y;
                    AnimatorSprite__DrawFrame(&player->picture);

                    player->label.pos.x = player->plate.pos.x + TAB_LABEL_X;
                    player->label.pos.y = player->plate.pos.y;
                    AnimatorSprite__DrawFrame(&player->label);
                    break;

                default:
                    player->text.pos.x = player->plate.pos.x + TAB_TEXT_X;
                    player->text.pos.y = player->plate.pos.y + TAB_TEXT_Y;
                    AnimatorSprite__DrawFrame(&player->text);
                    break;
            }

            player->tab.pos.x = player->plate.pos.x;
            player->tab.pos.y = player->plate.pos.y;
            AnimatorSprite__DrawFrame(&player->tab);
        }
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #8
	ldr r0, =VSLobbyMenu__sVars
	ldr r0, [r0, #0]
	str r0, [sp]
	bl VSState__NotLoaded
	cmp r0, #0
	beq _021633AC
	b _021634EA
_021633AC:
	ldr r4, [sp]
	ldr r1, =0x000005EC
	ldr r0, [sp]
	add r4, #0xec
	add r0, r0, r1
	str r0, [sp, #4]
	cmp r4, r0
	bne _021633BE
	b _021634EA
_021633BE:
	ldr r7, [sp]
	ldr r6, [sp]
	add r7, #0x88
	add r6, #0x24
_021633C6:
	mov r0, #0
	ldrsh r0, [r4, r0]
	strh r0, [r6, #8]
	mov r0, #2
	ldrsh r0, [r4, r0]
	strh r0, [r6, #0xa]
	mov r0, r6
	bl AnimatorSprite__DrawFrame
	mov r0, #0x9d
	lsl r0, r0, #2
	ldr r0, [r4, r0]
	cmp r0, #0
	beq _021633F4
	mov r0, #0
	ldrsh r0, [r4, r0]
	strh r0, [r7, #8]
	mov r0, #2
	ldrsh r0, [r4, r0]
	strh r0, [r7, #0xa]
	mov r0, r7
	bl AnimatorSprite__DrawFrame
_021633F4:
	ldr r0, [sp]
	ldr r1, [r0, #4]
	mov r0, #1
	tst r0, r1
	bne _02163418
	mov r1, #8
	ldrsh r1, [r6, r1]
	mov r0, #0x65
	lsl r0, r0, #2
	add r0, r4, r0
	add r1, #8
	strh r1, [r0, #8]
	mov r1, #0xa
	ldrsh r1, [r6, r1]
	add r1, #8
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
_02163418:
	mov r0, #0x27
	lsl r0, r0, #4
	ldr r0, [r4, r0]
	cmp r0, #0
	bne _0216342C
	mov r0, #0x9f
	lsl r0, r0, #2
	ldr r0, [r4, r0]
	cmp r0, #0
	ble _021634DC
_0216342C:
	mov r0, #0
	ldrsh r0, [r4, r0]
	mov r1, #0x9f
	add r5, r4, #4
	add r0, #0xc0
	strh r0, [r5, #8]
	mov r0, #2
	lsl r1, r1, #2
	ldr r1, [r4, r1]
	ldrsh r0, [r4, r0]
	asr r1, r1, #0xc
	add r0, r0, r1
	add r0, #0x1a
	strh r0, [r5, #0xa]
	mov r0, r5
	bl AnimatorSprite__DrawFrame
	mov r0, #0x27
	lsl r0, r0, #4
	ldr r0, [r4, r0]
	cmp r0, #0xc
	bhi _021634AC
	add r0, r0, r0
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_02163464:
	.hword _021634DC - _02163464 - 2
	.hword _021634AC - _02163464 - 2
	.hword _021634AC - _02163464 - 2
	.hword _021634AC - _02163464 - 2
	.hword _021634AC - _02163464 - 2
	.hword _021634AC - _02163464 - 2
	.hword _021634AC - _02163464 - 2
	.hword _0216347E - _02163464 - 2
	.hword _0216347E - _02163464 - 2
	.hword _0216347E - _02163464 - 2
	.hword _0216347E - _02163464 - 2
	.hword _021634AC - _02163464 - 2
	.hword _0216347E - _02163464 - 2
_0216347E:
	mov r1, #8
	ldrsh r1, [r5, r1]
	mov r0, r4
	add r0, #0xcc
	sub r1, #8
	strh r1, [r0, #8]
	mov r1, #0xa
	ldrsh r1, [r5, r1]
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	mov r1, #8
	ldrsh r1, [r5, r1]
	mov r0, r4
	add r0, #0x68
	sub r1, #0x2a
	strh r1, [r0, #8]
	mov r1, #0xa
	ldrsh r1, [r5, r1]
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
	b _021634C6
_021634AC:
	mov r1, #8
	ldrsh r1, [r5, r1]
	mov r0, #0x13
	lsl r0, r0, #4
	add r0, r4, r0
	sub r1, #0xb2
	strh r1, [r0, #8]
	mov r1, #0xa
	ldrsh r1, [r5, r1]
	sub r1, #8
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
_021634C6:
	mov r1, #8
	mov r0, #0x7e
	lsl r0, r0, #2
	ldrsh r1, [r5, r1]
	add r0, r4, r0
	strh r1, [r0, #8]
	mov r1, #0xa
	ldrsh r1, [r5, r1]
	strh r1, [r0, #0xa]
	bl AnimatorSprite__DrawFrame
_021634DC:
	mov r0, #0xa
	lsl r0, r0, #6
	add r4, r4, r0
	ldr r0, [sp, #4]
	cmp r4, r0
	beq _021634EA
	b _021633C6
_021634EA:
	add sp, #8
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Sets who is told when the plates start and end coming in and going out. Local and online versus.
NONMATCH_FUNC void VSState__SetCallback(VSStateCallback callback, void *context)
{
#ifdef NON_MATCHING
    VSState *work = VSLobbyMenu__sVars.state;

    work->callback        = callback;
    work->callbackContext = context;
#else
    // clang-format off
	ldr r2, =VSLobbyMenu__sVars
	ldr r3, [r2, #0]
	ldr r2, =0x00000624
	str r0, [r3, r2]
	add r0, r2, #4
	str r1, [r3, r0]
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Makes the canvas where the names (and scores) are written, on a background of 16 colors. Local and online versus.
NONMATCH_FUNC void VSState__InitText(FontFile *font, u32 bgID, u32 paletteRow, u32 vramPos)
{
#ifdef NON_MATCHING
    VSState *work = VSLobbyMenu__sVars.state;

    work->font = font;
    if (work->pixels != NULL)
        HeapFree(HEAP_SYSTEM, work->pixels);
    work->pixels = HeapAllocHead(HEAP_SYSTEM, CANVAS_PIXELS);
    MI_CpuClearFast(work->pixels, CANVAS_PIXELS);

    TilePixels__ClearBackground(work->useEngineB, bgID);
    TileCanvas__Init(&work->canvas, work->useEngineB, bgID, TILECANVAS_FLAG_NONE, CANVAS_X, CANVAS_Y, CANVAS_WIDTH, CANVAS_HEIGHT, work->pixels, TILECANVAS_COLORS_16,
                     vramPos * PALETTE_BYTES);
    TileCanvas__WriteMappings(&work->canvas, paletteRow);

    switch (work->useEngineB)
    {
        case FALSE:
            QueueUncompressedPalette((void *)FontAnimator__Palettes[1], 4, PALETTE_MODE_SPRITE, HW_BG_PLTT + paletteRow * PALETTE_BYTES + sizeof(GXRgb));
            break;

        case TRUE:
            QueueUncompressedPalette((void *)FontAnimator__Palettes[1], 4, PALETTE_MODE_SPRITE, HW_DB_BG_PLTT + paletteRow * PALETTE_BYTES + sizeof(GXRgb));
            break;
    }

    VRAMSystem__GFXControl[work->useEngineB]->bgPosition[bgID].x = 0;
    VRAMSystem__GFXControl[work->useEngineB]->bgPosition[bgID].y = VRAMSystem__GFXControl[work->useEngineB]->bgPosition[bgID].x;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x1c
	mov r6, r1
	ldr r1, =VSLobbyMenu__sVars
	mov r5, r2
	ldr r4, [r1, #0]
	ldr r1, =0x000005EC
	mov r7, r3
	str r0, [r4, r1]
	add r1, #0x34
	ldr r0, [r4, r1]
	cmp r0, #0
	beq _0216352E
	bl _FreeHEAP_SYSTEM
_0216352E:
	mov r0, #0x21
	lsl r0, r0, #8
	bl _AllocHeadHEAP_SYSTEM
	mov r1, #0x62
	lsl r1, r1, #4
	str r0, [r4, r1]
	mov r2, #0x21
	ldr r1, [r4, r1]
	mov r0, #0
	lsl r2, r2, #8
	bl MIi_CpuClearFast
	ldr r0, [r4, #8]
	mov r1, r6
	bl TilePixels__ClearBackground
	mov r0, #4
	str r0, [sp]
	mov r0, #8
	str r0, [sp, #4]
	mov r0, #0x18
	str r0, [sp, #8]
	mov r0, #0xb
	str r0, [sp, #0xc]
	mov r0, #0x62
	lsl r0, r0, #4
	ldr r1, [r4, r0]
	sub r0, #0x30
	str r1, [sp, #0x10]
	mov r3, #0
	str r3, [sp, #0x14]
	lsl r1, r7, #5
	str r1, [sp, #0x18]
	ldr r1, [r4, #8]
	add r0, r4, r0
	mov r2, r6
	bl TileCanvas__Init
	mov r0, #0x5f
	lsl r0, r0, #4
	add r0, r4, r0
	mov r1, r5
	bl TileCanvas__WriteMappings
	ldr r0, [r4, #8]
	cmp r0, #0
	beq _02163594
	cmp r0, #1
	beq _021635A6
	b _021635B6
_02163594:
	ldr r3, =0x05000002
	lsl r5, r5, #5
	ldr r0, =FontAnimator__Palettes+0x00000008
	mov r1, #4
	mov r2, #0
	add r3, r5, r3
	bl QueueUncompressedPalette
	b _021635B6
_021635A6:
	ldr r3, =0x05000402
	lsl r5, r5, #5
	ldr r0, =FontAnimator__Palettes+0x00000008
	mov r1, #4
	mov r2, #0
	add r3, r5, r3
	bl QueueUncompressedPalette
_021635B6:
	ldr r1, [r4, #8]
	ldr r2, =VRAMSystem__GFXControl
	lsl r1, r1, #2
	ldr r1, [r2, r1]
	lsl r0, r6, #2
	mov r3, #0
	strh r3, [r1, r0]
	ldr r1, [r4, #8]
	lsl r1, r1, #2
	ldr r2, [r2, r1]
	ldrh r1, [r2, r0]
	add r0, r2, r0
	strh r1, [r0, #2]
	add sp, #0x1c
	pop {r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Writes a player's name on its plate, and its score when the plates have no 1P and 2P (online play). A NULL name
// only clears the row. Local and online versus.
NONMATCH_FUNC void VSState__DrawPlayerInfo(u32 slot, const char16 *name, u32 score)
{
#ifdef NON_MATCHING
    VSState *work         = VSLobbyMenu__sVars.state;
    VSStatePlayer *player = &work->players[slot];
    BOOL showScore        = work->flags & VSSTATE_FLAG_NO_NUMBERS;
    s32 nameX;
    s32 nameY;
    s32 scoreX;
    s32 scoreY;
    s32 row;

    if (slot != 1)
    {
        nameX = NAME_X;
        nameY = ROW_FIRST;
        if (showScore)
        {
            scoreX = SCORE_X;
            scoreY = nameY;
        }
    }
    else
    {
        nameX = NAME_X;
        nameY = ROW_SECOND;
        if (showScore)
        {
            scoreX = SCORE_X;
            scoreY = nameY;
        }
    }

    row = nameY / TILE_PIXELS;
    TileCanvas__ClearRect(&work->canvas, 0, row, CANVAS_RIGHT, row + (FontFile__GetPixelHeight(work->font) + TILE_PIXELS - 1) / TILE_PIXELS);

    if (name != NULL)
    {
        MI_CpuCopy16(name, player->name, sizeof(player->name));
        player->name[NAME_LENGTH] = 0;
        player->score             = score;
        FontFile__PrintUnicodeOnCanvas(work->font, 0, 0, &work->canvas, nameX, nameY, 0, FALSE, FONTFILE_ALIGN_DEFAULT, NULL, sNameFormat, player->name);
        if (showScore)
        {
            FontFile__PrintUnicodeOnCanvas(work->font, SCORE_SPACING, 0, &work->canvas, scoreX, scoreY, 0, FALSE, FONTFILE_ALIGN_TOP_RIGHT, NULL, sScoreFormat,
                                           player->score);
        }
    }

    TileCanvas__UploadAll(&work->canvas);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x38
	str r1, [sp, #0x20]
	ldr r1, =VSLobbyMenu__sVars
	str r2, [sp, #0x24]
	ldr r5, [r1, #0]
	mov r1, #0xa
	mov r2, r5
	lsl r1, r1, #6
	add r2, #0xec
	mul r1, r0
	add r6, r2, r1
	ldr r2, [r5, #4]
	mov r1, #1
	mov r7, r2
	and r7, r1
	cmp r0, #1
	beq _02163622
	mov r0, #0x18
	mov r4, #4
	str r0, [sp, #0x30]
	cmp r7, #0
	beq _02163632
	mov r0, #0xb8
	str r0, [sp, #0x2c]
	str r4, [sp, #0x28]
	b _02163632
_02163622:
	mov r0, #0x18
	mov r4, #0x36
	str r0, [sp, #0x30]
	cmp r7, #0
	beq _02163632
	mov r0, #0xb8
	str r0, [sp, #0x2c]
	str r4, [sp, #0x28]
_02163632:
	asr r0, r4, #2
	lsr r0, r0, #0x1d
	add r0, r4, r0
	asr r0, r0, #3
	str r0, [sp, #0x34]
	ldr r0, =0x000005EC
	ldr r0, [r5, r0]
	bl FontFile__GetPixelHeight
	add r1, r0, #7
	asr r0, r1, #2
	lsr r0, r0, #0x1d
	add r0, r1, r0
	asr r1, r0, #3
	ldr r0, [sp, #0x34]
	ldr r2, [sp, #0x34]
	add r0, r0, r1
	lsl r0, r0, #0x10
	lsr r0, r0, #0x10
	str r0, [sp]
	mov r0, #0x5f
	lsl r0, r0, #4
	lsl r2, r2, #0x10
	add r0, r5, r0
	mov r1, #0
	lsr r2, r2, #0x10
	mov r3, #0x17
	bl TileCanvas__ClearRect
	ldr r0, [sp, #0x20]
	cmp r0, #0
	beq _021636EA
	mov r1, #0x97
	lsl r1, r1, #2
	add r1, r6, r1
	mov r2, #0x12
	bl MIi_CpuCopy16
	mov r0, #0x9b
	lsl r0, r0, #2
	mov r1, #0
	strh r1, [r6, r0]
	mov r2, r0
	ldr r1, [sp, #0x24]
	add r2, #0xc
	str r1, [r6, r2]
	ldr r1, [sp, #0x30]
	sub r0, #0x10
	str r1, [sp]
	str r4, [sp, #4]
	mov r1, #0
	str r1, [sp, #8]
	str r1, [sp, #0xc]
	str r1, [sp, #0x10]
	str r1, [sp, #0x14]
	ldr r1, =0x0217EC94
	ldr r3, =0x000005EC
	str r1, [sp, #0x18]
	add r0, r6, r0
	str r0, [sp, #0x1c]
	ldr r0, [r5, r3]
	mov r1, #0
	add r3, r3, #4
	mov r2, r1
	add r3, r5, r3
	bl FontFile__PrintUnicodeOnCanvas
	cmp r7, #0
	beq _021636EA
	ldr r0, [sp, #0x2c]
	mov r2, #0
	str r0, [sp]
	ldr r0, [sp, #0x28]
	ldr r3, =0x000005EC
	str r0, [sp, #4]
	str r2, [sp, #8]
	str r2, [sp, #0xc]
	mov r0, #9
	str r0, [sp, #0x10]
	ldr r0, =0x0217EC9C
	str r2, [sp, #0x14]
	str r0, [sp, #0x18]
	mov r0, #0x9e
	lsl r0, r0, #2
	ldr r0, [r6, r0]
	mov r1, #8
	str r0, [sp, #0x1c]
	ldr r0, [r5, r3]
	add r3, r3, #4
	add r3, r5, r3
	bl FontFile__PrintUnicodeOnCanvas
_021636EA:
	mov r0, #0x5f
	lsl r0, r0, #4
	add r0, r5, r0
	bl TileCanvas__UploadAll
	add sp, #0x38
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// VSState__DrawPlayerInfo of a name of a given length. Local and online versus.
NONMATCH_FUNC void VSState__SetPlayerInfoEx(u8 slot, const char16 *name, u16 nameLength, u32 score)
{
#ifdef NON_MATCHING
    char16 buffer[NAME_BUFFER_LENGTH];

    if (name != NULL && nameLength != 0)
    {
        MI_CpuCopy16(name, buffer, nameLength * sizeof(char16));
        buffer[nameLength] = 0;
        VSState__DrawPlayerInfo(slot, buffer, score);
    }
    else
    {
        VSState__DrawPlayerInfo(slot, NULL, score);
    }
#else
    // clang-format off
	push {r4, r5, r6, lr}
	sub sp, #0x18
	mov r5, r0
	mov r4, r2
	mov r6, r3
	cmp r1, #0
	beq _02163738
	cmp r4, #0
	beq _02163738
	mov r0, r1
	add r1, sp, #0
	lsl r2, r4, #1
	bl MIi_CpuCopy16
	mov r2, #0
	lsl r0, r4, #1
	add r1, sp, #0
	strh r2, [r1, r0]
	mov r0, r5
	mov r2, r6
	bl VSState__DrawPlayerInfo
	add sp, #0x18
	pop {r4, r5, r6, pc}
_02163738:
	mov r0, r5
	mov r1, #0
	mov r2, r6
	bl VSState__DrawPlayerInfo
	add sp, #0x18
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Writes the console's own player on a plate. Local and online versus.
NONMATCH_FUNC void VSState__SetPlayerInfo(u8 slot, u32 score)
{
#ifdef NON_MATCHING
    VSState__SetPlayerInfoEx(slot, (const char16 *)&saveGame, SaveGame__GetPlayerNameLength((SaveBlockSystem *)&saveGame), score);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, =saveGame
	mov r4, r1
	bl SaveGame__GetPlayerNameLength
	lsl r0, r0, #0x10
	lsr r2, r0, #0x10
	ldr r1, =saveGame
	mov r0, r5
	mov r3, r4
	bl VSState__SetPlayerInfoEx
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Draws or not the mark over a player's plate. Local and online versus.
NONMATCH_FUNC void VSState__SetPlayerMark(u32 slot, BOOL marked)
{
#ifdef NON_MATCHING
    VSState *work = VSLobbyMenu__sVars.state;

    work->players[slot].marked = marked;
#else
    // clang-format off
	push {r3, r4}
	ldr r2, =VSLobbyMenu__sVars
	mov r3, r0
	ldr r4, [r2, #0]
	mov r2, #0xa
	lsl r2, r2, #6
	mul r3, r2
	add r0, r4, r3
	add r2, #0xe0
	str r1, [r0, r2]
	pop {r3, r4}
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Changes what the tab under a player's plate shows (VSStateStatus); 'value' picks the choice. Local and online
// versus.
NONMATCH_FUNC void VSState__SetPlayerStatus(u32 slot, u32 status, u32 value)
{
#ifdef NON_MATCHING
    VSState *work         = VSLobbyMenu__sVars.state;
    VSStatePlayer *player = &work->players[slot];

    if (player->status == status)
        return;
    player->status = status;

    if (status != VSSTATE_STATUS_HIDDEN)
    {
        if (status == VSSTATE_STATUS_TEXT_0)
            AnimatorSprite__SetAnimation(&player->plate, 2);
        else
            AnimatorSprite__SetAnimation(&player->plate, 1);
    }

    switch (status)
    {
        case VSSTATE_STATUS_HIDDEN:
            player->label.flags |= ANIMATOR_FLAG_DISABLE_DRAW;
            player->picture.flags |= ANIMATOR_FLAG_DISABLE_DRAW;
            player->text.flags |= ANIMATOR_FLAG_DISABLE_DRAW;
            return;

        case VSSTATE_STATUS_TEXT_0:
            AnimatorSprite__SetAnimation(&player->text, 0);
            AnimatorSprite__SetAnimation(&player->tab, 0);
            AnimatorSprite__SetAnimation(&player->tab, 13);
            break;

        case VSSTATE_STATUS_TEXT_1:
            AnimatorSprite__SetAnimation(&player->text, 1);
            AnimatorSprite__SetAnimation(&player->tab, 1);
            break;

        case VSSTATE_STATUS_TEXT_2:
            AnimatorSprite__SetAnimation(&player->text, 2);
            AnimatorSprite__SetAnimation(&player->tab, 0);
            break;

        case VSSTATE_STATUS_TEXT_3:
            AnimatorSprite__SetAnimation(&player->text, 3);
            AnimatorSprite__SetAnimation(&player->tab, 0);
            break;

        case VSSTATE_STATUS_TEXT_5:
            AnimatorSprite__SetAnimation(&player->text, 5);
            AnimatorSprite__SetAnimation(&player->tab, 0);
            break;

        case VSSTATE_STATUS_TEXT_4:
            AnimatorSprite__SetAnimation(&player->text, 4);
            AnimatorSprite__SetAnimation(&player->tab, 0);
            break;

        case VSSTATE_STATUS_CHOICE_2:
            AnimatorSprite__SetAnimation(&player->picture, 2);
            AnimatorSprite__SetAnimation(&player->label, value + 4);
            AnimatorSprite__SetAnimation(&player->tab, 1);
            goto choice;

        case VSSTATE_STATUS_CHOICE_3:
            AnimatorSprite__SetAnimation(&player->picture, 3);
            AnimatorSprite__SetAnimation(&player->label, value + 4);
            AnimatorSprite__SetAnimation(&player->tab, 1);
            goto choice;

        case VSSTATE_STATUS_TEXT_6:
            AnimatorSprite__SetAnimation(&player->text, 6);
            AnimatorSprite__SetAnimation(&player->tab, 1);
            break;

        case VSSTATE_STATUS_CHOICE_14:
            AnimatorSprite__SetAnimation(&player->picture, 14);
            AnimatorSprite__SetAnimation(&player->label, value + 4);
            AnimatorSprite__SetAnimation(&player->tab, 1);
            goto choice;

        case VSSTATE_STATUS_CHOICE_BY_16:
            AnimatorSprite__SetAnimation(&player->picture, value + 16);
            AnimatorSprite__SetAnimation(&player->label, 15);
            AnimatorSprite__SetAnimation(&player->tab, 1);
            goto choice;

        case VSSTATE_STATUS_CHOICE_BY_25:
            AnimatorSprite__SetAnimation(&player->picture, value + 25);
            AnimatorSprite__SetAnimation(&player->label, 15);
            AnimatorSprite__SetAnimation(&player->tab, 1);
            goto choice;

        default:
            return;
    }

    player->label.flags |= ANIMATOR_FLAG_DISABLE_DRAW;
    player->picture.flags |= ANIMATOR_FLAG_DISABLE_DRAW;
    player->text.flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
    return;

choice:
    player->label.flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
    player->picture.flags &= ~ANIMATOR_FLAG_DISABLE_DRAW;
    player->text.flags |= ANIMATOR_FLAG_DISABLE_DRAW;
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r5, r1
	ldr r1, =VSLobbyMenu__sVars
	mov r6, r2
	ldr r3, [r1, #0]
	mov r1, #0xa
	lsl r1, r1, #6
	mov r2, r0
	mov r0, r1
	add r3, #0xec
	mul r2, r1
	add r4, r3, r2
	sub r0, #0x10
	ldr r0, [r4, r0]
	cmp r0, r5
	bne _021637A6
	b _021639EE
_021637A6:
	sub r1, #0x10
	str r5, [r4, r1]
	cmp r5, #0
	beq _021637C4
	cmp r5, #1
	bne _021637BC
	add r0, r4, #4
	mov r1, #2
	bl AnimatorSprite__SetAnimation
	b _021637C4
_021637BC:
	add r0, r4, #4
	mov r1, #1
	bl AnimatorSprite__SetAnimation
_021637C4:
	cmp r5, #0xc
	bls _021637CA
	b _021639EE
_021637CA:
	add r0, r5, r5
	add r0, pc
	ldrh r0, [r0, #6]
	lsl r0, r0, #0x10
	asr r0, r0, #0x10
	add pc, r0
_021637D6:
	.hword _021637F0 - _021637D6 - 2
	.hword _0216381A - _021637D6 - 2
	.hword _02163840 - _021637D6 - 2
	.hword _0216385A - _021637D6 - 2
	.hword _02163874 - _021637D6 - 2
	.hword _0216388E - _021637D6 - 2
	.hword _021638A8 - _021637D6 - 2
	.hword _02163928 - _021637D6 - 2
	.hword _0216394E - _021637D6 - 2
	.hword _021638C2 - _021637D6 - 2
	.hword _021638E8 - _021637D6 - 2
	.hword _0216390E - _021637D6 - 2
	.hword _02163974 - _021637D6 - 2
_021637F0:
	mov r0, r4
	add r0, #0xa4
	ldr r0, [r0, #0]
	mov r1, #1
	mov r2, r0
	mov r0, r4
	orr r2, r1
	add r0, #0xa4
	str r2, [r0]
	mov r2, #0x42
	lsl r2, r2, #2
	ldr r0, [r4, r2]
	orr r0, r1
	str r0, [r4, r2]
	mov r0, r2
	add r0, #0x64
	ldr r0, [r4, r0]
	add r2, #0x64
	orr r0, r1
	str r0, [r4, r2]
	pop {r4, r5, r6, pc}
_0216381A:
	mov r0, #0x13
	lsl r0, r0, #4
	add r0, r4, r0
	mov r1, #0
	bl AnimatorSprite__SetAnimation
	mov r0, #0x7e
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #0
	bl AnimatorSprite__SetAnimation
	mov r0, #0x7e
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #0xd
	bl AnimatorSprite__SetAnimation
	b _0216399A
_02163840:
	mov r0, #0x13
	lsl r0, r0, #4
	add r0, r4, r0
	mov r1, #1
	bl AnimatorSprite__SetAnimation
	mov r0, #0x7e
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #1
	bl AnimatorSprite__SetAnimation
	b _0216399A
_0216385A:
	mov r0, #0x13
	lsl r0, r0, #4
	add r0, r4, r0
	mov r1, #2
	bl AnimatorSprite__SetAnimation
	mov r0, #0x7e
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #0
	bl AnimatorSprite__SetAnimation
	b _0216399A
_02163874:
	mov r0, #0x13
	lsl r0, r0, #4
	add r0, r4, r0
	mov r1, #3
	bl AnimatorSprite__SetAnimation
	mov r0, #0x7e
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #0
	bl AnimatorSprite__SetAnimation
	b _0216399A
_0216388E:
	mov r0, #0x13
	lsl r0, r0, #4
	add r0, r4, r0
	mov r1, #5
	bl AnimatorSprite__SetAnimation
	mov r0, #0x7e
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #0
	bl AnimatorSprite__SetAnimation
	b _0216399A
_021638A8:
	mov r0, #0x13
	lsl r0, r0, #4
	add r0, r4, r0
	mov r1, #4
	bl AnimatorSprite__SetAnimation
	mov r0, #0x7e
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #0
	bl AnimatorSprite__SetAnimation
	b _0216399A
_021638C2:
	mov r0, r4
	add r0, #0xcc
	mov r1, #2
	bl AnimatorSprite__SetAnimation
	add r1, r6, #4
	mov r0, r4
	lsl r1, r1, #0x10
	add r0, #0x68
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	mov r0, #0x7e
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #1
	bl AnimatorSprite__SetAnimation
	b _021639C6
_021638E8:
	mov r0, r4
	add r0, #0xcc
	mov r1, #3
	bl AnimatorSprite__SetAnimation
	add r1, r6, #4
	mov r0, r4
	lsl r1, r1, #0x10
	add r0, #0x68
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	mov r0, #0x7e
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #1
	bl AnimatorSprite__SetAnimation
	b _021639C6
_0216390E:
	mov r0, #0x13
	lsl r0, r0, #4
	add r0, r4, r0
	mov r1, #6
	bl AnimatorSprite__SetAnimation
	mov r0, #0x7e
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #1
	bl AnimatorSprite__SetAnimation
	b _0216399A
_02163928:
	mov r0, r4
	add r0, #0xcc
	mov r1, #0xe
	bl AnimatorSprite__SetAnimation
	add r1, r6, #4
	mov r0, r4
	lsl r1, r1, #0x10
	add r0, #0x68
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	mov r0, #0x7e
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #1
	bl AnimatorSprite__SetAnimation
	b _021639C6
_0216394E:
	add r6, #0x10
	mov r0, r4
	lsl r1, r6, #0x10
	add r0, #0xcc
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	mov r0, r4
	add r0, #0x68
	mov r1, #0xf
	bl AnimatorSprite__SetAnimation
	mov r0, #0x7e
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #1
	bl AnimatorSprite__SetAnimation
	b _021639C6
_02163974:
	add r6, #0x19
	mov r0, r4
	lsl r1, r6, #0x10
	add r0, #0xcc
	lsr r1, r1, #0x10
	bl AnimatorSprite__SetAnimation
	mov r0, r4
	add r0, #0x68
	mov r1, #0xf
	bl AnimatorSprite__SetAnimation
	mov r0, #0x7e
	lsl r0, r0, #2
	add r0, r4, r0
	mov r1, #1
	bl AnimatorSprite__SetAnimation
	b _021639C6
_0216399A:
	mov r0, r4
	add r0, #0xa4
	ldr r0, [r0, #0]
	mov r1, #1
	mov r2, r0
	mov r0, r4
	orr r2, r1
	add r0, #0xa4
	str r2, [r0]
	mov r2, #0x42
	lsl r2, r2, #2
	ldr r0, [r4, r2]
	orr r0, r1
	str r0, [r4, r2]
	mov r0, r2
	add r0, #0x64
	ldr r1, [r4, r0]
	mov r0, #1
	bic r1, r0
	add r2, #0x64
	str r1, [r4, r2]
	pop {r4, r5, r6, pc}
_021639C6:
	mov r0, r4
	add r0, #0xa4
	ldr r2, [r0, #0]
	mov r1, #1
	mov r0, r4
	bic r2, r1
	add r0, #0xa4
	str r2, [r0]
	mov r2, #0x42
	lsl r2, r2, #2
	ldr r0, [r4, r2]
	bic r0, r1
	str r0, [r4, r2]
	mov r0, r2
	add r0, #0x64
	ldr r1, [r4, r0]
	mov r0, #1
	orr r0, r1
	add r2, #0x64
	str r0, [r4, r2]
_021639EE:
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The flags the plates were made with, or 0 without plates. Local and online versus.
NONMATCH_FUNC u32 VSState__GetFlags(void)
{
#ifdef NON_MATCHING
    VSState *work = VSLobbyMenu__sVars.state;

    if (VSState__NotLoaded())
        return 0;

    return work->flags;
#else
    // clang-format off
	push {r4, lr}
	ldr r0, =VSLobbyMenu__sVars
	ldr r4, [r0, #0]
	bl VSState__NotLoaded
	cmp r0, #0
	beq _02163A06
	mov r0, #0
	pop {r4, pc}
_02163A06:
	ldr r0, [r4, #4]
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Releases the sprites; the work is left as not loaded. Local and online versus.
NONMATCH_FUNC void VSState__ReleaseAnimators(VSState *work)
{
#ifdef NON_MATCHING
    VSStatePlayer *player;

    if (VSState__NotLoaded())
        return;

    AnimatorSprite__Release(&work->plate);
    AnimatorSprite__Release(&work->mark);

    for (player = &work->players[0]; player != &work->players[PLAYER_COUNT]; player++)
    {
        AnimatorSprite__Release(&player->plate);
        AnimatorSprite__Release(&player->label);
        AnimatorSprite__Release(&player->picture);
        AnimatorSprite__Release(&player->text);
        if ((work->flags & VSSTATE_FLAG_NO_NUMBERS) == 0)
            AnimatorSprite__Release(&player->number);
        AnimatorSprite__Release(&player->tab);
    }

    work->active = FALSE;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r5, r0
	bl VSState__NotLoaded
	cmp r0, #0
	bne _02163A82
	mov r0, r5
	add r0, #0x24
	bl AnimatorSprite__Release
	mov r0, r5
	add r0, #0x88
	bl AnimatorSprite__Release
	ldr r0, =0x000005EC
	mov r4, r5
	add r4, #0xec
	add r6, r5, r0
	cmp r4, r6
	beq _02163A7E
	mov r7, #1
_02163A3A:
	add r0, r4, #4
	bl AnimatorSprite__Release
	mov r0, r4
	add r0, #0x68
	bl AnimatorSprite__Release
	mov r0, r4
	add r0, #0xcc
	bl AnimatorSprite__Release
	mov r0, #0x13
	lsl r0, r0, #4
	add r0, r4, r0
	bl AnimatorSprite__Release
	ldr r0, [r5, #4]
	tst r0, r7
	bne _02163A6A
	mov r0, #0x65
	lsl r0, r0, #2
	add r0, r4, r0
	bl AnimatorSprite__Release
_02163A6A:
	mov r0, #0x7e
	lsl r0, r0, #2
	add r0, r4, r0
	bl AnimatorSprite__Release
	mov r0, #0xa
	lsl r0, r0, #6
	add r4, r4, r0
	cmp r4, r6
	bne _02163A3A
_02163A7E:
	mov r0, #0
	str r0, [r5]
_02163A82:
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Whether VSState__InitText made the canvas of the names.
NONMATCH_FUNC BOOL VSState__HasText(VSState *work)
{
#ifdef NON_MATCHING
    if (work->pixels != NULL)
        return TRUE;

    return FALSE;
#else
    // clang-format off
	mov r1, #0x62
	lsl r1, r1, #4
	ldr r0, [r0, r1]
	cmp r0, #0
	beq _02163A96
	mov r0, #1
	bx lr
_02163A96:
	mov r0, #0
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The second plate has come in: tells the callback and shows the names. Local and online versus.
NONMATCH_FUNC void VSState__OpenTweenCallback(TweenTaskEvent event, TweenTask *tween, void *arg)
{
#ifdef NON_MATCHING
    VSState *work = arg;

    if (event != TWEENTASK_EVENT_DESTROY_SENT)
        return;

    if (work->callback != NULL)
        work->callback(VSSTATE_EVENT_OPENED, work, work->callbackContext);

    if (VSState__HasText(work))
    {
        switch (work->useEngineB)
        {
            case FALSE:
                GX_SetVisiblePlane(GX_GetVisiblePlane() | (1 << work->canvas.bgID));
                break;

            case TRUE:
                GXS_SetVisiblePlane(GXS_GetVisiblePlane() | (1 << work->canvas.bgID));
                break;
        }
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r4, r2
	cmp r0, #5
	bne _02163B1C
	ldr r2, =0x00000624
	ldr r3, [r4, r2]
	cmp r3, #0
	beq _02163AB6
	add r2, r2, #4
	ldr r2, [r4, r2]
	mov r0, #1
	mov r1, r4
	blx r3
_02163AB6:
	mov r0, r4
	bl VSState__HasText
	cmp r0, #0
	beq _02163B1C
	ldr r0, [r4, #8]
	cmp r0, #0
	beq _02163ACC
	cmp r0, #1
	beq _02163AF6
	pop {r3, r4, r5, pc}
_02163ACC:
	mov r1, #1
	lsl r1, r1, #0x1a
	ldr r2, [r1, #0]
	mov r0, #0x1f
	lsl r0, r0, #8
	and r0, r2
	lsr r2, r0, #8
	ldr r3, [r1, #0]
	ldr r0, =0xFFFFE0FF
	mov r5, #1
	and r0, r3
	mov r3, #6
	lsl r3, r3, #8
	ldrh r3, [r4, r3]
	mov r4, r5
	lsl r4, r3
	orr r2, r4
	lsl r2, r2, #8
	orr r0, r2
	str r0, [r1]
	pop {r3, r4, r5, pc}
_02163AF6:
	ldr r1, =0x04001000
	mov r0, #0x1f
	ldr r2, [r1, #0]
	lsl r0, r0, #8
	and r0, r2
	lsr r2, r0, #8
	ldr r3, [r1, #0]
	ldr r0, =0xFFFFE0FF
	mov r5, #1
	and r0, r3
	mov r3, #6
	lsl r3, r3, #8
	ldrh r3, [r4, r3]
	mov r4, r5
	lsl r4, r3
	orr r2, r4
	lsl r2, r2, #8
	orr r0, r2
	str r0, [r1]
_02163B1C:
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// The second plate has gone out: tells the callback and releases the sprites. Local and online versus.
NONMATCH_FUNC void VSState__CloseTweenCallback(TweenTaskEvent event, TweenTask *tween, void *arg)
{
#ifdef NON_MATCHING
    VSState *work = arg;

    if (event != TWEENTASK_EVENT_DESTROY_SENT)
        return;

    if (work->callback != NULL)
        work->callback(VSSTATE_EVENT_CLOSED, work, work->callbackContext);

    VSState__ReleaseAnimators(work);
#else
    // clang-format off
	push {r4, lr}
	mov r4, r2
	cmp r0, #5
	bne _02163B4C
	ldr r2, =0x00000624
	ldr r3, [r4, r2]
	cmp r3, #0
	beq _02163B46
	add r2, r2, #4
	ldr r2, [r4, r2]
	mov r0, #3
	mov r1, r4
	blx r3
_02163B46:
	mov r0, r4
	bl VSState__ReleaseAnimators
_02163B4C:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>
