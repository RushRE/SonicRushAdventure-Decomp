#include <game/util/confirmDialog.h>
#include <game/audio/sysSound.h>
#include <game/file/binaryBundle.h>
#include <game/graphics/renderCore.h>
#include <game/graphics/vramSystem.h>
#include <game/input/padInput.h>
#include <game/object/objDraw.h>
#include <game/system/allocator.h>

// --------------------
// CONSTANTS
// --------------------

// files of bb/dmwf_yes.bb: the buttons in each language, by OSLanguage, and the icon
#define BUTTONS_FILE_WIFI_ICON 6

// file of bb/nl.bb
#define CURSOR_FILE_CURSOR 9

#define BUTTON_LEFT_X   0x54 // from the position of the buttons
#define BUTTON_RIGHT_X  0xAC
#define BUTTON_CENTER_X 0x80
#define BUTTON_Y        0x60
#define CURSOR_OFFSET_X -0x18 // from the button it is on
#define CURSOR_OFFSET_Y -2

#define SHOW_SELECTION_TIME 0x20 // frames the chosen button is shown for

#define BUTTON_PALETTE_COUNT 4  // a palette for each: the two buttons, the cursor and the icon
#define TEXT_COLOR_INDEX     15 // the color of the palette the buttons' text has
#define PALETTE_ROWS         16 // of an engine

// the window of a dialog, in tiles
#define WINDOW_START_X 3
#define WINDOW_START_Y 5
#define WINDOW_WIDTH   0x1A
#define WINDOW_HEIGHT  0xE

// its text
#define TEXT_START_X             4
#define TEXT_START_Y             6
#define TEXT_WIDTH               0x18
#define TEXT_HEIGHT              0xC
#define TEXT_HEIGHT_BUTTONS      8
#define TEXT_MIDDLE              0x30 // in pixels
#define TEXT_MIDDLE_BUTTONS      0x20
#define TEXT_PALETTE             1
#define TEXT_CHARACTERS_PER_CALL 4

#define DIALOG_BUTTONS_Y       0x20 // the buttons, from the position of the dialog
#define DIALOG_FRAME_RED       2    // the window's frame whose buttons have the text in the color below
#define DIALOG_FRAME_RED_COLOR GX_RGB(7, 2, 2)
#define DIALOG_ANIM_DURATION   10

// --------------------
// ENUMS
// --------------------

enum ConfirmButtonsAnim_
{
    CONFIRMBUTTONS_ANIM_YES_WIFI,          // yes, for the type with the icon
    CONFIRMBUTTONS_ANIM_YES_WIFI_SELECTED,
    CONFIRMBUTTONS_ANIM_YES_WIFI_HOVER,
    CONFIRMBUTTONS_ANIM_YES,
    CONFIRMBUTTONS_ANIM_YES_SELECTED,
    CONFIRMBUTTONS_ANIM_YES_HOVER,
    CONFIRMBUTTONS_ANIM_NO,
    CONFIRMBUTTONS_ANIM_NO_SELECTED,
    CONFIRMBUTTONS_ANIM_NO_HOVER,
    CONFIRMBUTTONS_ANIM_OK,
    CONFIRMBUTTONS_ANIM_OK_SELECTED,
};

enum ConfirmButtonsWifiAnim_
{
    CONFIRMBUTTONS_WIFI_ANIM_IDLE,
    CONFIRMBUTTONS_WIFI_ANIM_SELECTED,
    CONFIRMBUTTONS_WIFI_ANIM_HOVER,
};

enum ConfirmButtonsCursorAnim_
{
    CONFIRMBUTTONS_CURSOR_ANIM_CURSOR = 1,
};

// --------------------
// VARIABLES
// --------------------

char ConfirmButtons__buttonsPath[] = "bb/dmwf_yes.bb";
char ConfirmButtons__cursorPath[]  = "bb/nl.bb";

// --------------------
// INLINE FUNCTIONS
// --------------------

RUSH_INLINE VRAMPixelKey ConfirmButtons__AllocVram(ConfirmButtons *work, GetSpriteSizeFunc getSpriteSize, void *sprite)
{
    u16 size = getSpriteSize(sprite);

    return VRAMSystem__AllocSpriteVram(work->useEngineB, size);
}

RUSH_INLINE void ConfirmButtons__SetAnim(AnimatorSprite *animator, u16 animID)
{
    if (animator->animID != animID)
        AnimatorSprite__SetAnimation(animator, animID);
}

RUSH_INLINE void ConfirmButtons__PlaceYesNo(ConfirmButtons *work)
{
    work->aniButton[0].pos.x = work->position.x + BUTTON_LEFT_X;
    work->aniButton[0].pos.y = work->position.y + BUTTON_Y;
    work->aniButton[1].pos.x = work->position.x + BUTTON_RIGHT_X;
    work->aniButton[1].pos.y = work->position.y + BUTTON_Y;
}

RUSH_INLINE void ConfirmButtons__DrawWifiIcon(ConfirmButtons *work)
{
    work->aniWifiIcon.pos.x = work->aniButton[0].pos.x;
    work->aniWifiIcon.pos.y = work->aniButton[0].pos.y;
    AnimatorSprite__ProcessAnimationFast(&work->aniWifiIcon);
    AnimatorSprite__DrawFrame(&work->aniWifiIcon);
}

RUSH_INLINE void ConfirmButtons__DrawYesNo(ConfirmButtons *work)
{
    AnimatorSprite__ProcessAnimationFast(&work->aniButton[0]);
    AnimatorSprite__ProcessAnimationFast(&work->aniButton[1]);
    AnimatorSprite__DrawFrame(&work->aniButton[0]);
    AnimatorSprite__DrawFrame(&work->aniButton[1]);
}

RUSH_INLINE void ConfirmButtons__DrawOK(ConfirmButtons *work)
{
    work->aniButton[0].pos.x = work->position.x + BUTTON_CENTER_X;
    work->aniButton[0].pos.y = work->position.y + BUTTON_Y;
    AnimatorSprite__ProcessAnimationFast(&work->aniButton[0]);
    AnimatorSprite__DrawFrame(&work->aniButton[0]);
}

// --------------------
// FUNCTIONS
// --------------------

// Loads the sprites of the buttons, in the language of the console.
NONMATCH_FUNC void ConfirmButtons__LoadAssets(ConfirmButtons *work)
{
#ifdef NON_MATCHING
    work->type      = CONFIRMBUTTONS_TYPE_CLOSED;
    work->selection = CONFIRMBUTTONS_SELECTION_NONE;
    MI_CpuClear16(work->aniButton, sizeof(work->aniButton));

    work->sprButtons  = ReadFileFromBundle(ConfirmButtons__buttonsPath, GetGameLanguage(), BINARYBUNDLE_AUTO_ALLOC_HEAD);
    work->sprCursor   = ReadFileFromBundle(ConfirmButtons__cursorPath, CURSOR_FILE_CURSOR, BINARYBUNDLE_AUTO_ALLOC_HEAD);
    work->sprWifiIcon = ReadFileFromBundle(ConfirmButtons__buttonsPath, BUTTONS_FILE_WIFI_ICON, BINARYBUNDLE_AUTO_ALLOC_HEAD);

    work->state = NULL;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r0, #4
	str r0, [r4, #4]
	str r0, [r4, #8]
	add r1, r4, #0x94
	mov r0, #0
	mov r2, #0xc8
	bl MIi_CpuClear16
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	cmp r0, #5
	addls pc, pc, r0, lsl #2
	b _020644DC
_020644B8:
	b _020644D0
	b _020644D0
	b _020644D0
	b _020644D0
	b _020644D0
	b _020644D0
_020644D0:
	bl RenderCore_GetLanguagePtr
	ldrb r0, [r0, #0]
	b _020644E0
_020644DC:
	mov r0, #1
_020644E0:
	mov r1, r0, lsl #0x10
	ldr r0, =ConfirmButtons__buttonsPath
	mov r1, r1, lsr #0x10
	mov r2, #0
	bl ReadFileFromBundle
	str r0, [r4, #0x234]
	ldr r0, =ConfirmButtons__cursorPath
	mov r1, #9
	mov r2, #0
	bl ReadFileFromBundle
	str r0, [r4, #0x238]
	ldr r0, =ConfirmButtons__buttonsPath
	mov r1, #6
	mov r2, #0
	bl ReadFileFromBundle
	str r0, [r4, #0x23c]
	mov r0, #0
	str r0, [r4, #0x240]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Frees the sprites of the buttons.
NONMATCH_FUNC void ConfirmButtons__Release(ConfirmButtons *work)
{
#ifdef NON_MATCHING
    if (work->sprWifiIcon != NULL)
    {
        HeapFree(HEAP_USER, work->sprWifiIcon);
        work->sprWifiIcon = NULL;
    }

    if (work->sprCursor != NULL)
    {
        HeapFree(HEAP_USER, work->sprCursor);
        work->sprCursor = NULL;
    }

    if (work->sprButtons != NULL)
    {
        HeapFree(HEAP_USER, work->sprButtons);
        work->sprButtons = NULL;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldr r0, [r4, #0x23c]
	cmp r0, #0
	beq _02064554
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4, #0x23c]
_02064554:
	ldr r0, [r4, #0x238]
	cmp r0, #0
	beq _0206456C
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4, #0x238]
_0206456C:
	ldr r0, [r4, #0x234]
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4, #0x234]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Starts to show the buttons. They take four rows of the palettes, from paletteRow on.
NONMATCH_FUNC void ConfirmButtons__Open(ConfirmButtons *work, ConfirmButtonsType type, BOOL useEngineB, u16 paletteRow, u8 oamPriority, u8 oamOrder)
{
#ifdef NON_MATCHING
    work->hoverID     = 0;
    work->timer       = 0;
    work->type        = type;
    work->useEngineB  = useEngineB;
    work->position.x  = 0;
    work->position.y  = 0;
    work->paletteRow  = paletteRow;
    work->oamPriority = oamPriority;
    work->oamOrder    = oamOrder;
    work->textColor   = 0;
    work->selection   = CONFIRMBUTTONS_SELECTION_NONE;
    work->state       = ConfirmButtons__State_Init;
#else
    // clang-format off
	mov ip, #0
	strh ip, [r0]
	strh ip, [r0, #2]
	str r1, [r0, #4]
	str r2, [r0, #0x224]
	add r1, r0, #0x200
	strh ip, [r1, #0x28]
	strh ip, [r1, #0x2a]
	ldrb r2, [sp]
	strh r3, [r1, #0x2c]
	ldrb r3, [sp, #4]
	strb r2, [r0, #0x22e]
	mov r2, #4
	strb r3, [r0, #0x22f]
	strh ip, [r1, #0x30]
	ldr r1, =ConfirmButtons__State_Init
	str r2, [r0, #8]
	str r1, [r0, #0x240]
	bx lr
// clang-format on
#endif
}

// Moves the buttons.
NONMATCH_FUNC void ConfirmButtons__SetPosition(ConfirmButtons *work, s16 x, s16 y)
{
#ifdef NON_MATCHING
    work->position.x = x;
    work->position.y = y;
#else
    // clang-format off
	add r0, r0, #0x200
	strh r1, [r0, #0x28]
	strh r2, [r0, #0x2a]
	bx lr
// clang-format on
#endif
}

// Runs the buttons for a frame.
NONMATCH_FUNC void ConfirmButtons__Process(ConfirmButtons *work)
{
#ifdef NON_MATCHING
    if (work->state != NULL)
        work->state(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0x240]
	cmp r1, #0
	ldmeqia sp!, {r3, pc}
	blx r1
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Returns TRUE when there are no buttons on the screen: they weren't opened, or one was chosen already.
NONMATCH_FUNC BOOL ConfirmButtons__IsClosed(ConfirmButtons *work)
{
#ifdef NON_MATCHING
    return work->state == NULL;
#else
    // clang-format off
	ldr r0, [r0, #0x240]
	cmp r0, #0
	moveq r0, #1
	movne r0, #0
	bx lr
// clang-format on
#endif
}

// Takes the buttons away with none of them chosen.
NONMATCH_FUNC void ConfirmButtons__Close(ConfirmButtons *work)
{
#ifdef NON_MATCHING
    work->timer     = 0;
    work->selection = CONFIRMBUTTONS_SELECTION_NONE;

    switch (work->type)
    {
        case CONFIRMBUTTONS_TYPE_YES_NO:
        case CONFIRMBUTTONS_TYPE_YES_NO_WIFI:
            work->state = ConfirmButtons__State_EndYesNo;
            break;

        case CONFIRMBUTTONS_TYPE_OK:
            work->state = ConfirmButtons__State_EndOK;
            break;
    }
#else
    // clang-format off
	mov r1, #0
	strh r1, [r0, #2]
	mov r1, #4
	str r1, [r0, #8]
	ldr r1, [r0, #4]
	cmp r1, #0
	beq _02064640
	cmp r1, #1
	beq _0206464C
	cmp r1, #2
	bxne lr
_02064640:
	ldr r1, =ConfirmButtons__State_EndYesNo
	str r1, [r0, #0x240]
	bx lr
_0206464C:
	ldr r1, =ConfirmButtons__State_EndOK
	str r1, [r0, #0x240]
	bx lr
// clang-format on
#endif
}

// Returns the button that was chosen.
NONMATCH_FUNC ConfirmButtonsSelection ConfirmButtons__GetSelection(ConfirmButtons *work)
{
#ifdef NON_MATCHING
    return work->selection;
#else
    // clang-format off
	ldr r0, [r0, #8]
	bx lr
// clang-format on
#endif
}

// Prepares the sprites and the areas of the touch screen.
NONMATCH_FUNC void ConfirmButtons__State_Init(ConfirmButtons *work)
{
#ifdef NON_MATCHING
    GXOBJVRamModeChar mode;
    VRAMPaletteKey vramPalette;
    GetSpriteSizeFunc getSpriteSize;

    if (!work->useEngineB)
    {
        mode        = GX_GetOBJVRamModeChar();
        vramPalette = VRAM_OBJ_PLTT;
    }
    else
    {
        mode        = GXS_GetOBJVRamModeChar();
        vramPalette = VRAM_DB_OBJ_PLTT;
    }

    switch (mode)
    {
        case GX_OBJVRAMMODE_CHAR_1D_32K:
        default:
            getSpriteSize = Sprite__GetSpriteSize1;
            break;

        case GX_OBJVRAMMODE_CHAR_1D_64K:
            getSpriteSize = Sprite__GetSpriteSize2;
            break;

        case GX_OBJVRAMMODE_CHAR_1D_128K:
        case GX_OBJVRAMMODE_CHAR_1D_256K:
            getSpriteSize = Sprite__GetSpriteSize3;
            break;
    }

    TouchField__Init(&work->touchField);
    work->touchField.mode = TOUCHFIELD_MODE_0;

    if (work->type == CONFIRMBUTTONS_TYPE_YES_NO || work->type == CONFIRMBUTTONS_TYPE_YES_NO_WIFI)
    {
        VRAMPixelKey vramPixels = ConfirmButtons__AllocVram(work, getSpriteSize, work->sprButtons);
        AnimatorSprite__Init(&work->aniButton[0], work->sprButtons, CONFIRMBUTTONS_ANIM_YES, ANIMATOR_FLAG_NONE, work->useEngineB, PIXEL_MODE_SPRITE, vramPixels, PALETTE_MODE_SPRITE, vramPalette,
                             work->oamPriority, work->oamOrder);
        work->aniButton[0].cParam.palette = work->paletteRow;

        vramPixels = ConfirmButtons__AllocVram(work, getSpriteSize, work->sprButtons);
        AnimatorSprite__Init(&work->aniButton[1], work->sprButtons, CONFIRMBUTTONS_ANIM_NO, ANIMATOR_FLAG_NONE, work->useEngineB, PIXEL_MODE_SPRITE, vramPixels, PALETTE_MODE_SPRITE, vramPalette,
                             work->oamPriority, work->oamOrder);
        work->aniButton[1].cParam.palette = work->paletteRow + 1;

        TouchField__InitAreaSprite(&work->touchArea[0], &work->aniButton[0], 0, 0, NULL, NULL);
        TouchField__InitAreaSprite(&work->touchArea[1], &work->aniButton[1], 0, 0, NULL, NULL);
        TouchField__AddArea(&work->touchField, &work->touchArea[0], TOUCHAREA_PRIORITY_FIRST);
        TouchField__AddArea(&work->touchField, &work->touchArea[1], TOUCHAREA_PRIORITY_FIRST);
    }
    else
    {
        VRAMPixelKey vramPixels = ConfirmButtons__AllocVram(work, getSpriteSize, work->sprButtons);
        AnimatorSprite__Init(&work->aniButton[0], work->sprButtons, CONFIRMBUTTONS_ANIM_OK, ANIMATOR_FLAG_NONE, work->useEngineB, PIXEL_MODE_SPRITE, vramPixels, PALETTE_MODE_SPRITE, vramPalette,
                             work->oamPriority, work->oamOrder);
        work->aniButton[0].cParam.palette = work->paletteRow;

        TouchField__InitAreaSprite(&work->touchArea[0], &work->aniButton[0], 0, 0, NULL, NULL);
        TouchField__AddArea(&work->touchField, &work->touchArea[0], TOUCHAREA_PRIORITY_FIRST);
    }

    VRAMPixelKey vramPixels = ConfirmButtons__AllocVram(work, getSpriteSize, work->sprCursor);
    AnimatorSprite__Init(&work->aniCursor, work->sprCursor, CONFIRMBUTTONS_CURSOR_ANIM_CURSOR, ANIMATOR_FLAG_NONE, work->useEngineB, PIXEL_MODE_SPRITE, vramPixels, PALETTE_MODE_SPRITE,
                         vramPalette, work->oamPriority, work->oamOrder);
    work->aniCursor.flags |= ANIMATOR_FLAG_DISABLE_LOOPING;
    work->aniCursor.cParam.palette = work->paletteRow + 2;

    vramPixels = ConfirmButtons__AllocVram(work, getSpriteSize, work->sprWifiIcon);
    AnimatorSprite__Init(&work->aniWifiIcon, work->sprWifiIcon, CONFIRMBUTTONS_WIFI_ANIM_IDLE, ANIMATOR_FLAG_NONE, work->useEngineB, PIXEL_MODE_SPRITE, vramPixels, PALETTE_MODE_SPRITE,
                         vramPalette, work->oamPriority, work->oamOrder);
    work->aniWifiIcon.cParam.palette = work->paletteRow + 3;

    work->timer = 0;
    switch (work->type)
    {
        case CONFIRMBUTTONS_TYPE_YES_NO:
        case CONFIRMBUTTONS_TYPE_YES_NO_WIFI:
            work->state = ConfirmButtons__State_StartYesNo;
            break;

        case CONFIRMBUTTONS_TYPE_OK:
            work->state = ConfirmButtons__State_StartOK;
            break;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, lr}
	sub sp, sp, #0x1c
	mov r6, r0
	ldr r0, [r6, #0x224]
	cmp r0, #0
	bne _02064694
	mov r0, #0x4000000
	ldr r1, [r0, #0]
	ldr r0, =0x00300010
	ldr r5, =0x05000200
	b _020646A4
_02064694:
	ldr r1, =0x04001000
	ldr r0, =0x00300010
	ldr r1, [r1, #0]
	ldr r5, =0x05000600
_020646A4:
	and r2, r1, r0
	ldr r1, =0x00100010
	cmp r2, r1
	bgt _020646C4
	bge _020646F0
	cmp r2, #0x10
	beq _020646E8
	b _02064700
_020646C4:
	add r0, r1, #0x100000
	cmp r2, r0
	bgt _020646D8
	beq _020646F8
	b _02064700
_020646D8:
	add r0, r1, #0x200000
	cmp r2, r0
	beq _020646F8
	b _02064700
_020646E8:
	ldr r4, =Sprite__GetSpriteSize1
	b _02064704
_020646F0:
	ldr r4, =Sprite__GetSpriteSize2
	b _02064704
_020646F8:
	ldr r4, =Sprite__GetSpriteSize3
	b _02064704
_02064700:
	ldr r4, =Sprite__GetSpriteSize1
_02064704:
	add r0, r6, #0xc
	bl TouchField__Init
	mov r0, #0
	str r0, [r6, #0x18]
	ldr r0, [r6, #4]
	cmp r0, #0
	cmpne r0, #2
	ldr r0, [r6, #0x234]
	bne _02064838
	blx r4
	mov r1, r0
	ldr r0, [r6, #0x224]
	bl VRAMSystem__AllocSpriteVram
	ldr r1, [r6, #0x224]
	mov r3, #0
	stmia sp, {r1, r3}
	str r0, [sp, #8]
	str r3, [sp, #0xc]
	str r5, [sp, #0x10]
	ldrb r1, [r6, #0x22e]
	add r0, r6, #0x94
	mov r2, #3
	str r1, [sp, #0x14]
	ldrb r1, [r6, #0x22f]
	str r1, [sp, #0x18]
	ldr r1, [r6, #0x234]
	bl AnimatorSprite__Init
	add r0, r6, #0x200
	ldrh r0, [r0, #0x2c]
	strh r0, [r6, #0xe4]
	ldr r0, [r6, #0x234]
	blx r4
	mov r1, r0
	ldr r0, [r6, #0x224]
	bl VRAMSystem__AllocSpriteVram
	ldr r1, [r6, #0x224]
	mov r3, #0
	stmia sp, {r1, r3}
	str r0, [sp, #8]
	str r3, [sp, #0xc]
	str r5, [sp, #0x10]
	ldrb r1, [r6, #0x22e]
	add r0, r6, #0xf8
	mov r2, #6
	str r1, [sp, #0x14]
	ldrb r1, [r6, #0x22f]
	str r1, [sp, #0x18]
	ldr r1, [r6, #0x234]
	bl AnimatorSprite__Init
	add r0, r6, #0x200
	ldrh r1, [r0, #0x2c]
	mov r2, #0
	add r0, r6, #0x100
	add r1, r1, #1
	strh r1, [r0, #0x48]
	str r2, [sp]
	add r0, r6, #0x24
	add r1, r6, #0x94
	mov r3, r2
	str r2, [sp, #4]
	bl TouchField__InitAreaSprite
	mov r2, #0
	str r2, [sp]
	add r0, r6, #0x5c
	add r1, r6, #0xf8
	mov r3, r2
	str r2, [sp, #4]
	bl TouchField__InitAreaSprite
	ldr r2, =0x0000FFFF
	add r0, r6, #0xc
	add r1, r6, #0x24
	bl TouchField__AddArea
	ldr r2, =0x0000FFFF
	add r0, r6, #0xc
	add r1, r6, #0x5c
	bl TouchField__AddArea
	b _020648B8
_02064838:
	blx r4
	mov r1, r0
	ldr r0, [r6, #0x224]
	bl VRAMSystem__AllocSpriteVram
	ldr r1, [r6, #0x224]
	mov r3, #0
	stmia sp, {r1, r3}
	str r0, [sp, #8]
	str r3, [sp, #0xc]
	str r5, [sp, #0x10]
	ldrb r1, [r6, #0x22e]
	add r0, r6, #0x94
	mov r2, #9
	str r1, [sp, #0x14]
	ldrb r1, [r6, #0x22f]
	str r1, [sp, #0x18]
	ldr r1, [r6, #0x234]
	bl AnimatorSprite__Init
	add r0, r6, #0x200
	ldrh r1, [r0, #0x2c]
	mov r2, #0
	add r0, r6, #0x24
	strh r1, [r6, #0xe4]
	str r2, [sp]
	add r1, r6, #0x94
	mov r3, r2
	str r2, [sp, #4]
	bl TouchField__InitAreaSprite
	ldr r2, =0x0000FFFF
	add r0, r6, #0xc
	add r1, r6, #0x24
	bl TouchField__AddArea
_020648B8:
	ldr r0, [r6, #0x238]
	blx r4
	mov r1, r0
	ldr r0, [r6, #0x224]
	bl VRAMSystem__AllocSpriteVram
	ldr r1, [r6, #0x224]
	mov r3, #0
	stmia sp, {r1, r3}
	str r0, [sp, #8]
	str r3, [sp, #0xc]
	str r5, [sp, #0x10]
	ldrb r1, [r6, #0x22e]
	add r0, r6, #0x15c
	mov r2, #1
	str r1, [sp, #0x14]
	ldrb r1, [r6, #0x22f]
	str r1, [sp, #0x18]
	ldr r1, [r6, #0x238]
	bl AnimatorSprite__Init
	ldr r1, [r6, #0x198]
	add r0, r6, #0x200
	orr r1, r1, #4
	str r1, [r6, #0x198]
	ldrh r1, [r0, #0x2c]
	add r0, r6, #0x100
	add r1, r1, #2
	strh r1, [r0, #0xac]
	ldr r0, [r6, #0x23c]
	blx r4
	mov r1, r0
	ldr r0, [r6, #0x224]
	bl VRAMSystem__AllocSpriteVram
	mov r2, #0
	ldr r1, [r6, #0x224]
	mov r3, r2
	stmia sp, {r1, r2}
	str r0, [sp, #8]
	str r2, [sp, #0xc]
	str r5, [sp, #0x10]
	ldrb r1, [r6, #0x22e]
	add r0, r6, #0x1c0
	str r1, [sp, #0x14]
	ldrb r1, [r6, #0x22f]
	str r1, [sp, #0x18]
	ldr r1, [r6, #0x23c]
	bl AnimatorSprite__Init
	add r0, r6, #0x200
	ldrh r2, [r0, #0x2c]
	mov r1, #0
	add r2, r2, #3
	strh r2, [r0, #0x10]
	strh r1, [r6, #2]
	ldr r0, [r6, #4]
	cmp r0, #0
	beq _020649A8
	cmp r0, #1
	beq _020649B8
	cmp r0, #2
	addne sp, sp, #0x1c
	ldmneia sp!, {r3, r4, r5, r6, pc}
_020649A8:
	ldr r0, =ConfirmButtons__State_StartYesNo
	add sp, sp, #0x1c
	str r0, [r6, #0x240]
	ldmia sp!, {r3, r4, r5, r6, pc}
_020649B8:
	ldr r0, =ConfirmButtons__State_StartOK
	str r0, [r6, #0x240]
	add sp, sp, #0x1c
	ldmia sp!, {r3, r4, r5, r6, pc}
// clang-format on
#endif
}

// Yes or no: starts with the cursor on no.
NONMATCH_FUNC void ConfirmButtons__State_StartYesNo(ConfirmButtons *work)
{
#ifdef NON_MATCHING
    work->timer++;
    TouchField__ResetArea(&work->touchArea[0]);
    TouchField__ResetArea(&work->touchArea[1]);

    work->hoverID = CONFIRMBUTTONS_SELECTION_NO;
    work->timer   = 0;
    work->state   = ConfirmButtons__State_SelectYesNo;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldrh r1, [r4, #2]
	add r0, r4, #0x24
	add r1, r1, #1
	strh r1, [r4, #2]
	bl TouchField__ResetArea
	add r0, r4, #0x5c
	bl TouchField__ResetArea
	mov r0, #1
	strh r0, [r4]
	mov r1, #0
	ldr r0, =ConfirmButtons__State_SelectYesNo
	strh r1, [r4, #2]
	str r0, [r4, #0x240]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Yes or no: waits for a button to be chosen, with A, with B, which is always no, or by touching it.
NONMATCH_FUNC void ConfirmButtons__State_SelectYesNo(ConfirmButtons *work)
{
#ifdef NON_MATCHING
    u16 yesAnim;
    u16 noAnim;
    BOOL selected = FALSE;

    ConfirmButtons__PlaceYesNo(work);
    TouchField__Process(&work->touchField);

    if ((padInput.btnPress & PAD_BUTTON_A) != 0)
    {
        work->selection = work->hoverID == CONFIRMBUTTONS_SELECTION_YES ? CONFIRMBUTTONS_SELECTION_YES : CONFIRMBUTTONS_SELECTION_NO;
        selected        = TRUE;
        PlaySysMenuNavSfx(SYSSOUND_MENUNAV_DECIDE);
    }
    else if ((padInput.btnPress & PAD_BUTTON_B) != 0)
    {
        selected        = TRUE;
        work->hoverID   = CONFIRMBUTTONS_SELECTION_NO;
        work->selection = CONFIRMBUTTONS_SELECTION_NO;
        PlaySysMenuNavSfx(SYSSOUND_MENUNAV_DECIDE);
    }
    else if ((work->touchArea[0].responseFlags & TOUCHAREA_RESPONSE_40000) != 0)
    {
        work->selection = CONFIRMBUTTONS_SELECTION_YES;
        selected        = TRUE;
        PlaySysMenuNavSfx(SYSSOUND_MENUNAV_DECIDE);
    }
    else if ((work->touchArea[1].responseFlags & TOUCHAREA_RESPONSE_40000) != 0)
    {
        selected        = TRUE;
        work->selection = CONFIRMBUTTONS_SELECTION_NO;
        PlaySysMenuNavSfx(SYSSOUND_MENUNAV_DECIDE);
    }
    else if ((padInput.btnPress & PAD_KEY_RIGHT) != 0 || (work->touchArea[1].responseFlags & TOUCHAREA_RESPONSE_ENTERED_AREA_ALT) != 0)
    {
        if (work->hoverID != CONFIRMBUTTONS_SELECTION_NO)
        {
            AnimatorSprite__SetAnimation(&work->aniCursor, CONFIRMBUTTONS_CURSOR_ANIM_CURSOR);
            AnimatorSprite__SetAnimation(&work->aniWifiIcon, CONFIRMBUTTONS_WIFI_ANIM_IDLE);
            work->hoverID = CONFIRMBUTTONS_SELECTION_NO;

            if ((work->touchArea[1].responseFlags & TOUCHAREA_RESPONSE_ENTERED_AREA_ALT) == 0)
                PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
        }
    }
    else if ((padInput.btnPress & PAD_KEY_LEFT) != 0 || (work->touchArea[0].responseFlags & TOUCHAREA_RESPONSE_ENTERED_AREA_ALT) != 0)
    {
        if (work->hoverID != CONFIRMBUTTONS_SELECTION_YES)
        {
            AnimatorSprite__SetAnimation(&work->aniCursor, CONFIRMBUTTONS_CURSOR_ANIM_CURSOR);
            AnimatorSprite__SetAnimation(&work->aniWifiIcon, CONFIRMBUTTONS_WIFI_ANIM_HOVER);
            work->hoverID = CONFIRMBUTTONS_SELECTION_YES;

            if ((work->touchArea[0].responseFlags & TOUCHAREA_RESPONSE_ENTERED_AREA_ALT) == 0)
                PlaySysMenuNavSfx(SYSSOUND_MENUNAV_CURSOR);
        }
    }

    if (!selected)
    {
        work->aniCursor.pos.x = work->aniButton[work->hoverID].pos.x + CURSOR_OFFSET_X;
        work->aniCursor.pos.y = work->aniButton[work->hoverID].pos.y + CURSOR_OFFSET_Y;
        AnimatorSprite__ProcessAnimationFast(&work->aniCursor);
        AnimatorSprite__DrawFrame(&work->aniCursor);
    }

    if (work->type == CONFIRMBUTTONS_TYPE_YES_NO_WIFI)
        ConfirmButtons__DrawWifiIcon(work);

    if (work->hoverID == CONFIRMBUTTONS_SELECTION_YES)
    {
        yesAnim = work->type == CONFIRMBUTTONS_TYPE_YES_NO ? CONFIRMBUTTONS_ANIM_YES_HOVER : CONFIRMBUTTONS_ANIM_YES_WIFI_HOVER;
        noAnim  = CONFIRMBUTTONS_ANIM_NO;
    }
    else
    {
        yesAnim = work->type == CONFIRMBUTTONS_TYPE_YES_NO ? CONFIRMBUTTONS_ANIM_YES : CONFIRMBUTTONS_ANIM_YES_WIFI;
        noAnim  = CONFIRMBUTTONS_ANIM_NO_HOVER;
    }

    ConfirmButtons__SetTextColor(work);
    ConfirmButtons__SetAnim(&work->aniButton[0], yesAnim);
    ConfirmButtons__SetAnim(&work->aniButton[1], noAnim);
    ConfirmButtons__DrawYesNo(work);

    if (selected)
    {
        work->timer = 0;
        work->state = ConfirmButtons__State_ShowYesNo;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r5, r0
	add r1, r5, #0x200
	ldrsh r3, [r1, #0x28]
	add r2, r5, #0x100
	add r0, r5, #0xc
	add r3, r3, #0x54
	strh r3, [r5, #0x9c]
	ldrsh r3, [r1, #0x2a]
	mov r4, #0
	add r3, r3, #0x60
	strh r3, [r5, #0x9e]
	ldrsh r3, [r1, #0x28]
	add r3, r3, #0xac
	strh r3, [r2]
	ldrsh r1, [r1, #0x2a]
	add r1, r1, #0x60
	strh r1, [r2, #2]
	bl TouchField__Process
	ldr r0, =padInput
	ldrh r2, [r0, #4]
	tst r2, #1
	beq _02064AB8
	ldrh r0, [r5, #0]
	cmp r0, #0
	moveq r0, r4
	movne r0, #1
	str r0, [r5, #8]
	mov r0, #0
	mov r4, #1
	bl PlaySysMenuNavSfx
	b _02064BBC
_02064AB8:
	tst r2, #2
	beq _02064AD8
	mov r4, #1
	strh r4, [r5]
	mov r0, #0
	str r4, [r5, #8]
	bl PlaySysMenuNavSfx
	b _02064BBC
_02064AD8:
	ldr r1, [r5, #0x38]
	tst r1, #0x40000
	beq _02064AF8
	mov r0, r4
	str r0, [r5, #8]
	mov r4, #1
	bl PlaySysMenuNavSfx
	b _02064BBC
_02064AF8:
	ldr r0, [r5, #0x70]
	tst r0, #0x40000
	beq _02064B18
	mov r4, #1
	mov r0, #0
	str r4, [r5, #8]
	bl PlaySysMenuNavSfx
	b _02064BBC
_02064B18:
	tst r2, #0x10
	bne _02064B28
	tst r0, #0x400000
	beq _02064B6C
_02064B28:
	ldrh r0, [r5, #0]
	cmp r0, #1
	beq _02064BBC
	add r0, r5, #0x15c
	mov r1, #1
	bl AnimatorSprite__SetAnimation
	add r0, r5, #0x1c0
	mov r1, #0
	bl AnimatorSprite__SetAnimation
	mov r0, #1
	strh r0, [r5]
	ldr r0, [r5, #0x70]
	tst r0, #0x400000
	bne _02064BBC
	mov r0, #2
	bl PlaySysMenuNavSfx
	b _02064BBC
_02064B6C:
	tst r2, #0x20
	bne _02064B7C
	tst r1, #0x400000
	beq _02064BBC
_02064B7C:
	ldrh r0, [r5, #0]
	cmp r0, #0
	beq _02064BBC
	add r0, r5, #0x15c
	mov r1, #1
	bl AnimatorSprite__SetAnimation
	add r0, r5, #0x1c0
	mov r1, #2
	bl AnimatorSprite__SetAnimation
	mov r0, #0
	strh r0, [r5]
	ldr r0, [r5, #0x38]
	tst r0, #0x400000
	bne _02064BBC
	mov r0, #2
	bl PlaySysMenuNavSfx
_02064BBC:
	cmp r4, #0
	bne _02064C0C
	ldrh r2, [r5, #0]
	mov r3, #0x64
	mov r1, #0
	mla r0, r2, r3, r5
	ldrsh r0, [r0, #0x9c]
	add ip, r5, #0x100
	mov r2, r1
	sub r0, r0, #0x18
	strh r0, [ip, #0x64]
	ldrh lr, [r5]
	add r0, r5, #0x15c
	mla r3, lr, r3, r5
	ldrsh r3, [r3, #0x9e]
	sub r3, r3, #2
	strh r3, [ip, #0x66]
	bl AnimatorSprite__ProcessAnimation
	add r0, r5, #0x15c
	bl AnimatorSprite__DrawFrame
_02064C0C:
	ldr r0, [r5, #4]
	cmp r0, #2
	bne _02064C44
	ldrsh r0, [r5, #0x9c]
	add r3, r5, #0x100
	mov r1, #0
	strh r0, [r3, #0xc8]
	ldrsh ip, [r5, #0x9e]
	mov r2, r1
	add r0, r5, #0x1c0
	strh ip, [r3, #0xca]
	bl AnimatorSprite__ProcessAnimation
	add r0, r5, #0x1c0
	bl AnimatorSprite__DrawFrame
_02064C44:
	ldrh r0, [r5, #0]
	cmp r0, #0
	ldr r0, [r5, #4]
	bne _02064C68
	cmp r0, #0
	moveq r6, #5
	movne r6, #2
	mov r7, #6
	b _02064C78
_02064C68:
	cmp r0, #0
	moveq r6, #3
	movne r6, #0
	mov r7, #8
_02064C78:
	mov r0, r5
	bl ConfirmButtons__SetTextColor
	ldrh r0, [r5, #0xa0]
	cmp r0, r6
	beq _02064C98
	mov r1, r6
	add r0, r5, #0x94
	bl AnimatorSprite__SetAnimation
_02064C98:
	add r0, r5, #0x100
	ldrh r0, [r0, #4]
	cmp r0, r7
	beq _02064CB4
	mov r1, r7
	add r0, r5, #0xf8
	bl AnimatorSprite__SetAnimation
_02064CB4:
	mov r1, #0
	mov r2, r1
	add r0, r5, #0x94
	bl AnimatorSprite__ProcessAnimation
	mov r1, #0
	mov r2, r1
	add r0, r5, #0xf8
	bl AnimatorSprite__ProcessAnimation
	add r0, r5, #0x94
	bl AnimatorSprite__DrawFrame
	add r0, r5, #0xf8
	bl AnimatorSprite__DrawFrame
	cmp r4, #0
	ldmeqia sp!, {r3, r4, r5, r6, r7, pc}
	mov r1, #0
	ldr r0, =ConfirmButtons__State_ShowYesNo
	strh r1, [r5, #2]
	str r0, [r5, #0x240]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

// Yes or no: shows the chosen button for a while.
NONMATCH_FUNC void ConfirmButtons__State_ShowYesNo(ConfirmButtons *work)
{
#ifdef NON_MATCHING
    u16 yesAnim;
    u16 noAnim;

    ConfirmButtons__PlaceYesNo(work);

    if (work->type == CONFIRMBUTTONS_TYPE_YES_NO_WIFI)
    {
        if (work->selection == CONFIRMBUTTONS_SELECTION_YES)
            ConfirmButtons__SetAnim(&work->aniWifiIcon, CONFIRMBUTTONS_WIFI_ANIM_SELECTED);
        else
            ConfirmButtons__SetAnim(&work->aniWifiIcon, CONFIRMBUTTONS_WIFI_ANIM_IDLE);

        ConfirmButtons__DrawWifiIcon(work);
    }

    if (work->selection == CONFIRMBUTTONS_SELECTION_YES)
    {
        yesAnim = work->type == CONFIRMBUTTONS_TYPE_YES_NO ? CONFIRMBUTTONS_ANIM_YES_SELECTED : CONFIRMBUTTONS_ANIM_YES_WIFI_SELECTED;
        noAnim  = CONFIRMBUTTONS_ANIM_NO;
        work->aniButton[0].flags |= ANIMATOR_FLAG_DISABLE_LOOPING;
        work->aniButton[1].flags &= ~ANIMATOR_FLAG_DISABLE_LOOPING;
    }
    else
    {
        yesAnim = work->type == CONFIRMBUTTONS_TYPE_YES_NO ? CONFIRMBUTTONS_ANIM_YES : CONFIRMBUTTONS_ANIM_YES_WIFI;
        noAnim  = CONFIRMBUTTONS_ANIM_NO_SELECTED;
        work->aniButton[0].flags &= ~ANIMATOR_FLAG_DISABLE_LOOPING;
        work->aniButton[1].flags |= ANIMATOR_FLAG_DISABLE_LOOPING;
    }

    ConfirmButtons__SetTextColor(work);
    ConfirmButtons__SetAnim(&work->aniButton[0], yesAnim);
    ConfirmButtons__SetAnim(&work->aniButton[1], noAnim);
    ConfirmButtons__DrawYesNo(work);

    work->timer++;
    if (work->timer >= SHOW_SELECTION_TIME)
    {
        work->timer = 0;
        work->state = ConfirmButtons__State_EndYesNo;
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	add r0, r6, #0x200
	ldrsh r2, [r0, #0x28]
	add r1, r6, #0x100
	add r2, r2, #0x54
	strh r2, [r6, #0x9c]
	ldrsh r2, [r0, #0x2a]
	add r2, r2, #0x60
	strh r2, [r6, #0x9e]
	ldrsh r2, [r0, #0x28]
	add r2, r2, #0xac
	strh r2, [r1]
	ldrsh r0, [r0, #0x2a]
	add r0, r0, #0x60
	strh r0, [r1, #2]
	ldr r0, [r6, #4]
	cmp r0, #2
	bne _02064DBC
	ldr r0, [r6, #8]
	cmp r0, #0
	ldrh r0, [r1, #0xcc]
	bne _02064D7C
	cmp r0, #1
	beq _02064D90
	add r0, r6, #0x1c0
	mov r1, #1
	bl AnimatorSprite__SetAnimation
	b _02064D90
_02064D7C:
	cmp r0, #0
	beq _02064D90
	add r0, r6, #0x1c0
	mov r1, #0
	bl AnimatorSprite__SetAnimation
_02064D90:
	ldrsh r0, [r6, #0x9c]
	add r3, r6, #0x100
	mov r1, #0
	strh r0, [r3, #0xc8]
	ldrsh r4, [r6, #0x9e]
	mov r2, r1
	add r0, r6, #0x1c0
	strh r4, [r3, #0xca]
	bl AnimatorSprite__ProcessAnimation
	add r0, r6, #0x1c0
	bl AnimatorSprite__DrawFrame
_02064DBC:
	ldr r0, [r6, #8]
	cmp r0, #0
	ldr r0, [r6, #4]
	bne _02064DF4
	cmp r0, #0
	ldr r0, [r6, #0xd0]
	moveq r4, #4
	orr r0, r0, #4
	str r0, [r6, #0xd0]
	ldr r0, [r6, #0x134]
	movne r4, #1
	mov r5, #6
	bic r0, r0, #4
	b _02064E18
_02064DF4:
	cmp r0, #0
	ldr r0, [r6, #0xd0]
	moveq r4, #3
	bic r0, r0, #4
	str r0, [r6, #0xd0]
	ldr r0, [r6, #0x134]
	movne r4, #0
	mov r5, #7
	orr r0, r0, #4
_02064E18:
	str r0, [r6, #0x134]
	mov r0, r6
	bl ConfirmButtons__SetTextColor
	ldrh r0, [r6, #0xa0]
	cmp r0, r4
	beq _02064E3C
	mov r1, r4
	add r0, r6, #0x94
	bl AnimatorSprite__SetAnimation
_02064E3C:
	add r0, r6, #0x100
	ldrh r0, [r0, #4]
	cmp r0, r5
	beq _02064E58
	mov r1, r5
	add r0, r6, #0xf8
	bl AnimatorSprite__SetAnimation
_02064E58:
	mov r1, #0
	mov r2, r1
	add r0, r6, #0x94
	bl AnimatorSprite__ProcessAnimation
	mov r1, #0
	mov r2, r1
	add r0, r6, #0xf8
	bl AnimatorSprite__ProcessAnimation
	add r0, r6, #0x94
	bl AnimatorSprite__DrawFrame
	add r0, r6, #0xf8
	bl AnimatorSprite__DrawFrame
	ldrh r0, [r6, #2]
	add r0, r0, #1
	strh r0, [r6, #2]
	ldrh r0, [r6, #2]
	cmp r0, #0x20
	ldmloia sp!, {r4, r5, r6, pc}
	mov r1, #0
	ldr r0, =ConfirmButtons__State_EndYesNo
	strh r1, [r6, #2]
	str r0, [r6, #0x240]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Yes or no: goes on to take the buttons away.
NONMATCH_FUNC void ConfirmButtons__State_EndYesNo(ConfirmButtons *work)
{
#ifdef NON_MATCHING
    work->timer = 0;
    work->state = ConfirmButtons__State_Close;
#else
    // clang-format off
	mov r2, #0
	ldr r1, =ConfirmButtons__State_Close
	strh r2, [r0, #2]
	str r1, [r0, #0x240]
	bx lr
// clang-format on
#endif
}

// OK: starts.
NONMATCH_FUNC void ConfirmButtons__State_StartOK(ConfirmButtons *work)
{
#ifdef NON_MATCHING
    work->timer++;
    TouchField__ResetArea(&work->touchArea[0]);

    work->hoverID = 0;
    work->timer   = 0;
    work->state   = ConfirmButtons__State_SelectOK;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldrh r1, [r4, #2]
	add r0, r4, #0x24
	add r1, r1, #1
	strh r1, [r4, #2]
	bl TouchField__ResetArea
	mov r1, #0
	strh r1, [r4]
	ldr r0, =ConfirmButtons__State_SelectOK
	strh r1, [r4, #2]
	str r0, [r4, #0x240]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// OK: waits for A or for the button to be touched.
NONMATCH_FUNC void ConfirmButtons__State_SelectOK(ConfirmButtons *work)
{
#ifdef NON_MATCHING
    BOOL selected = FALSE;

    TouchField__Process(&work->touchField);

    if ((padInput.btnPress & PAD_BUTTON_A) != 0 || (work->touchArea[0].responseFlags & TOUCHAREA_RESPONSE_40000) != 0)
    {
        work->selection = CONFIRMBUTTONS_SELECTION_OK;
        selected        = TRUE;
        PlaySysMenuNavSfx(SYSSOUND_MENUNAV_DECIDE);
    }

    ConfirmButtons__SetAnim(&work->aniButton[0], CONFIRMBUTTONS_ANIM_OK);
    ConfirmButtons__SetTextColor(work);
    ConfirmButtons__DrawOK(work);

    if (selected)
    {
        work->timer = 0;
        work->state = ConfirmButtons__State_ShowOK;
    }
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	add r0, r5, #0xc
	mov r4, #0
	bl TouchField__Process
	ldr r0, =padInput
	ldrh r0, [r0, #4]
	tst r0, #1
	bne _02064F38
	ldr r0, [r5, #0x38]
	tst r0, #0x40000
	beq _02064F4C
_02064F38:
	mov r1, #2
	mov r0, #0
	str r1, [r5, #8]
	mov r4, #1
	bl PlaySysMenuNavSfx
_02064F4C:
	ldrh r0, [r5, #0xa0]
	cmp r0, #9
	beq _02064F64
	add r0, r5, #0x94
	mov r1, #9
	bl AnimatorSprite__SetAnimation
_02064F64:
	mov r0, r5
	bl ConfirmButtons__SetTextColor
	add r0, r5, #0x200
	ldrsh r3, [r0, #0x28]
	mov r1, #0
	mov r2, r1
	add r3, r3, #0x80
	strh r3, [r5, #0x9c]
	ldrsh r3, [r0, #0x2a]
	add r0, r5, #0x94
	add r3, r3, #0x60
	strh r3, [r5, #0x9e]
	bl AnimatorSprite__ProcessAnimation
	add r0, r5, #0x94
	bl AnimatorSprite__DrawFrame
	cmp r4, #0
	ldmeqia sp!, {r3, r4, r5, pc}
	mov r1, #0
	ldr r0, =ConfirmButtons__State_ShowOK
	strh r1, [r5, #2]
	str r0, [r5, #0x240]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// OK: shows the button pressed for a while.
NONMATCH_FUNC void ConfirmButtons__State_ShowOK(ConfirmButtons *work)
{
#ifdef NON_MATCHING
    ConfirmButtons__SetAnim(&work->aniButton[0], CONFIRMBUTTONS_ANIM_OK_SELECTED);
    ConfirmButtons__SetTextColor(work);
    work->aniButton[0].flags |= ANIMATOR_FLAG_DISABLE_LOOPING;
    ConfirmButtons__DrawOK(work);

    work->timer++;
    if (work->timer >= SHOW_SELECTION_TIME)
    {
        work->timer = 0;
        work->state = ConfirmButtons__State_EndYesNo;
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	ldrh r0, [r4, #0xa0]
	cmp r0, #0xa
	beq _02064FE4
	add r0, r4, #0x94
	mov r1, #0xa
	bl AnimatorSprite__SetAnimation
_02064FE4:
	mov r0, r4
	bl ConfirmButtons__SetTextColor
	ldr r1, [r4, #0xd0]
	add r0, r4, #0x200
	orr r1, r1, #4
	str r1, [r4, #0xd0]
	ldrsh r3, [r0, #0x28]
	mov r1, #0
	mov r2, r1
	add r3, r3, #0x80
	strh r3, [r4, #0x9c]
	ldrsh r3, [r0, #0x2a]
	add r0, r4, #0x94
	add r3, r3, #0x60
	strh r3, [r4, #0x9e]
	bl AnimatorSprite__ProcessAnimation
	add r0, r4, #0x94
	bl AnimatorSprite__DrawFrame
	ldrh r0, [r4, #2]
	add r0, r0, #1
	strh r0, [r4, #2]
	ldrh r0, [r4, #2]
	cmp r0, #0x20
	ldmloia sp!, {r4, pc}
	mov r1, #0
	ldr r0, =ConfirmButtons__State_EndYesNo
	strh r1, [r4, #2]
	str r0, [r4, #0x240]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// OK: goes on to take the button away.
NONMATCH_FUNC void ConfirmButtons__State_EndOK(ConfirmButtons *work)
{
#ifdef NON_MATCHING
    work->timer = 0;
    work->state = ConfirmButtons__State_Close;
#else
    // clang-format off
	mov r2, #0
	ldr r1, =ConfirmButtons__State_Close
	strh r2, [r0, #2]
	str r1, [r0, #0x240]
	bx lr
// clang-format on
#endif
}

// Frees the video memory of the buttons. The sprites stay loaded, to open them again.
NONMATCH_FUNC void ConfirmButtons__State_Close(ConfirmButtons *work)
{
#ifdef NON_MATCHING
    AnimatorSprite__Release(&work->aniButton[0]);
    AnimatorSprite__Release(&work->aniButton[1]);
    AnimatorSprite__Release(&work->aniCursor);
    AnimatorSprite__Release(&work->aniWifiIcon);

    MI_CpuClear16(work->aniButton, sizeof(work->aniButton));
    MI_CpuClear16(&work->aniCursor, sizeof(work->aniCursor));
    MI_CpuClear16(&work->aniWifiIcon, sizeof(work->aniWifiIcon));

    work->hoverID = 0;
    work->timer   = 0;
    work->state   = NULL;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x94
	bl AnimatorSprite__Release
	add r0, r4, #0xf8
	bl AnimatorSprite__Release
	add r0, r4, #0x15c
	bl AnimatorSprite__Release
	add r0, r4, #0x1c0
	bl AnimatorSprite__Release
	mov r0, #0
	add r1, r4, #0x94
	mov r2, #0xc8
	bl MIi_CpuClear16
	mov r0, #0
	add r1, r4, #0x15c
	mov r2, #0x64
	bl MIi_CpuClear16
	mov r0, #0
	add r1, r4, #0x1c0
	mov r2, #0x64
	bl MIi_CpuClear16
	mov r0, #0
	strh r0, [r4]
	strh r0, [r4, #2]
	str r0, [r4, #0x240]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Gives the text of the buttons its color, if one was asked for.
NONMATCH_FUNC void ConfirmButtons__SetTextColor(ConfirmButtons *work)
{
#ifdef NON_MATCHING
    u16 count = 2;

    if (work->textColor == 0)
        return;

    if (work->type == CONFIRMBUTTONS_TYPE_OK)
        count = 1;

    for (u16 i = 0; i < count; i++)
    {
        u16 row = work->aniButton[i].cParam.palette;
        if (work->useEngineB == GRAPHICS_ENGINE_B)
            row += PALETTE_ROWS;

        GXRgb *palette            = ObjDraw__GetHWPaletteRow(row);
        palette[TEXT_COLOR_INDEX] = work->textColor;
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, lr}
	mov r6, r0
	add r0, r6, #0x200
	ldrh r0, [r0, #0x30]
	mov r5, #2
	cmp r0, #0
	ldmeqia sp!, {r4, r5, r6, r7, r8, pc}
	ldr r0, [r6, #4]
	mov r4, #0
	cmp r0, #1
	moveq r5, #1
	cmp r5, #0
	ldmlsia sp!, {r4, r5, r6, r7, r8, pc}
	add r7, r6, #0x200
	mov r8, #0x64
_0206511C:
	mla r0, r4, r8, r6
	ldrh r0, [r0, #0xe4]
	ldr r1, [r6, #0x224]
	cmp r1, #1
	addeq r0, r0, #0x10
	moveq r0, r0, lsl #0x10
	moveq r0, r0, lsr #0x10
	bl ObjDraw__GetHWPaletteRow
	ldrh r2, [r7, #0x30]
	add r1, r4, #1
	mov r1, r1, lsl #0x10
	strh r2, [r0, #0x1e]
	cmp r5, r1, lsr #16
	mov r4, r1, lsr #0x10
	bhi _0206511C
	ldmia sp!, {r4, r5, r6, r7, r8, pc}
// clang-format on
#endif
}

// Prepares a dialog and loads the sprites of its buttons.
NONMATCH_FUNC void ConfirmDialog__Init(ConfirmDialog *work)
{
#ifdef NON_MATCHING
    MI_CpuClear32(work, sizeof(*work));

    ConfirmButtons__LoadAssets(&work->buttons);
    FontAnimator__Init(&work->fontAnimator);
    FontWindowAnimator__Init(&work->fontWindowAnimator);
    ConfirmDialog__SetState(work, NULL);
    work->flags = CONFIRMDIALOG_FLAG_NONE;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, r4
	mov r0, #0
	mov r2, #0x380
	bl MIi_CpuClear32
	mov r0, r4
	bl ConfirmButtons__LoadAssets
	add r0, r4, #0x244
	bl FontAnimator__Init
	add r0, r4, #0x308
	bl FontWindowAnimator__Init
	mov r0, r4
	mov r1, #0
	bl ConfirmDialog__SetState
	mov r0, #0
	str r0, [r4, #0x37c]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Frees a dialog.
NONMATCH_FUNC void ConfirmDialog__Release(ConfirmDialog *work)
{
#ifdef NON_MATCHING
    work->flags = CONFIRMDIALOG_FLAG_NONE;
    ConfirmDialog__SetState(work, NULL);
    FontWindowAnimator__Release(&work->fontWindowAnimator);
    FontAnimator__Release(&work->fontAnimator);
    ConfirmButtons__Release(&work->buttons);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	mov r1, #0
	str r1, [r4, #0x37c]
	bl ConfirmDialog__SetState
	add r0, r4, #0x308
	bl FontWindowAnimator__Release
	add r0, r4, #0x244
	bl FontAnimator__Release
	mov r0, r4
	bl ConfirmButtons__Release
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Shows a message, a sequence of mpcFile, with its buttons. The text takes a row of the palettes, the window the next
// one and the buttons the four after it.
NONMATCH_FUNC void ConfirmDialog__Open(ConfirmDialog *work, ConfirmButtonsType type, BOOL useEngineB, u16 paletteRow, u8 oamPriority, u8 oamOrder, FontWindow *window, void *mpcFile, u16 msgSequence, s32 unused,
                         u16 frame)
{
#ifdef NON_MATCHING
    work->type = type;

    u16 textHeight = ConfirmDialog__HasButtons(work) ? TEXT_HEIGHT_BUTTONS : TEXT_HEIGHT;
    FontAnimator__LoadFont2(&work->fontAnimator, window, FONTANIMATOR_FLAG_NONE, TEXT_START_X, TEXT_START_Y, TEXT_WIDTH, textHeight, useEngineB, oamPriority, oamOrder, paletteRow);
    FontAnimator__LoadMPCFile(&work->fontAnimator, mpcFile);
    FontAnimator__SetPaletteID(&work->fontAnimator, TEXT_PALETTE);
    FontAnimator__LoadPaletteFunc2(&work->fontAnimator);
    FontAnimator__SetMsgSequence(&work->fontAnimator, msgSequence);
    FontAnimator__InitStartPos(&work->fontAnimator, 1, 0);

    s32 middle    = ConfirmDialog__HasButtons(work) ? TEXT_MIDDLE_BUTTONS : TEXT_MIDDLE;
    s32 lineCount = FontAnimator__GetDialogLineCount(&work->fontAnimator, 0);
    FontAnimator__AdvanceLine(&work->fontAnimator, middle - lineCount * FontFile__GetPixelHeight(&window->font) / 2);

    FontWindowAnimator__Load2(&work->fontWindowAnimator, window, FONTWINDOWANIMATOR_FLAG_NONE, FONTWINDOWANIMATOR_ARC_WIN_SIMPLE, frame, WINDOW_START_X, WINDOW_START_Y, WINDOW_WIDTH, WINDOW_HEIGHT,
                              useEngineB, oamPriority, oamOrder, paletteRow + 1);

    ConfirmDialog__SetState(work, ConfirmDialog__State_StartOpening);

    if (ConfirmDialog__HasButtons(work))
    {
        ConfirmButtons__Open(&work->buttons, type, useEngineB, paletteRow + 2, oamPriority, oamOrder);

        if (frame == DIALOG_FRAME_RED)
            work->buttons.textColor = DIALOG_FRAME_RED_COLOR;
    }

    ConfirmDialog__SetPosition(work, work->x, work->y);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #0x24
	mov r8, r0
	mov r7, r1
	mov r6, r2
	mov r5, r3
	str r7, [r8, #0x374]
	bl ConfirmDialog__HasButtons
	cmp r0, #0
	movne r0, #8
	moveq r0, #0xc
	mov r1, #6
	mov r0, r0, lsl #0x10
	str r1, [sp]
	mov r1, #0x18
	str r1, [sp, #4]
	mov r0, r0, lsr #0x10
	str r0, [sp, #8]
	ldrb r1, [sp, #0x40]
	str r6, [sp, #0xc]
	ldrb r0, [sp, #0x44]
	str r1, [sp, #0x10]
	ldr r1, [sp, #0x48]
	str r0, [sp, #0x14]
	and r4, r5, #0xff
	add r0, r8, #0x244
	mov r2, #0
	mov r3, #4
	str r4, [sp, #0x18]
	bl FontAnimator__LoadFont2
	ldr r1, [sp, #0x4c]
	add r0, r8, #0x244
	bl FontAnimator__LoadMPCFile
	add r0, r8, #0x244
	mov r1, #1
	bl FontAnimator__SetPaletteID
	add r0, r8, #0x244
	bl FontAnimator__LoadPaletteFunc2
	ldrh r1, [sp, #0x50]
	add r0, r8, #0x244
	bl FontAnimator__SetMsgSequence
	add r0, r8, #0x244
	mov r1, #1
	mov r2, #0
	bl FontAnimator__InitStartPos
	mov r0, r8
	bl ConfirmDialog__HasButtons
	cmp r0, #0
	movne r4, #0x20
	add r0, r8, #0x244
	mov r1, #0
	moveq r4, #0x30
	bl FontAnimator__GetDialogLineCount
	mov r9, r0
	ldr r0, [sp, #0x48]
	bl FontFile__GetPixelHeight
	mul r0, r9, r0
	add r0, r0, r0, lsr #31
	sub r0, r4, r0, asr #1
	mov r1, r0, lsl #0x10
	add r0, r8, #0x244
	mov r1, r1, asr #0x10
	bl FontAnimator__AdvanceLine
	ldrh r2, [sp, #0x58]
	mov r1, #3
	mov r0, #5
	str r2, [sp]
	str r1, [sp, #4]
	str r0, [sp, #8]
	mov r0, #0x1a
	str r0, [sp, #0xc]
	mov r0, #0xe
	str r0, [sp, #0x10]
	add r0, r5, #1
	ldrb r2, [sp, #0x40]
	str r6, [sp, #0x14]
	ldrb r1, [sp, #0x44]
	str r2, [sp, #0x18]
	mov r2, #0
	str r1, [sp, #0x1c]
	and r0, r0, #0xff
	str r0, [sp, #0x20]
	ldr r1, [sp, #0x48]
	add r0, r8, #0x308
	mov r3, r2
	bl FontWindowAnimator__Load2
	ldr r1, =ConfirmDialog__State_StartOpening
	mov r0, r8
	bl ConfirmDialog__SetState
	mov r0, r8
	bl ConfirmDialog__HasButtons
	cmp r0, #0
	beq _02065388
	ldrb r1, [sp, #0x40]
	add r0, r5, #2
	mov r3, r0, lsl #0x10
	str r1, [sp]
	ldrb r4, [sp, #0x44]
	mov r0, r8
	mov r1, r7
	mov r2, r6
	mov r3, r3, lsr #0x10
	str r4, [sp, #4]
	bl ConfirmButtons__Open
	ldrh r0, [sp, #0x58]
	cmp r0, #2
	ldreq r1, =0x00000847
	addeq r0, r8, #0x200
	streqh r1, [r0, #0x30]
_02065388:
	add r0, r8, #0x300
	ldrsh r1, [r0, #0x70]
	ldrsh r2, [r0, #0x72]
	mov r0, r8
	bl ConfirmDialog__SetPosition
	add sp, sp, #0x24
	ldmia sp!, {r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

// Moves the window, its text and its buttons.
NONMATCH_FUNC void ConfirmDialog__SetPosition(ConfirmDialog *work, s16 x, s16 y)
{
#ifdef NON_MATCHING
    work->x = x;
    work->y = y;

    FontAnimator__SetSpriteStartPos(&work->fontAnimator, x, y);
    FontWindowAnimator__SetSpritePosition(&work->fontWindowAnimator, x, y);

    if (ConfirmDialog__HasButtons(work))
        ConfirmButtons__SetPosition(&work->buttons, x, y + DIALOG_BUTTONS_Y);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r6, r0
	mov r5, r1
	add r3, r6, #0x300
	mov r4, r2
	strh r5, [r3, #0x70]
	add r0, r6, #0x244
	strh r4, [r3, #0x72]
	bl FontAnimator__SetSpriteStartPos
	mov r1, r5
	mov r2, r4
	add r0, r6, #0x308
	bl FontWindowAnimator__SetSpritePosition
	mov r0, r6
	bl ConfirmDialog__HasButtons
	cmp r0, #0
	ldmeqia sp!, {r4, r5, r6, pc}
	add r0, r4, #0x20
	mov r1, r5, lsl #0x10
	mov r2, r0, lsl #0x10
	mov r0, r6
	mov r1, r1, asr #0x10
	mov r2, r2, asr #0x10
	bl ConfirmButtons__SetPosition
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Runs a dialog for a frame.
NONMATCH_FUNC void ConfirmDialog__Process(ConfirmDialog *work)
{
#ifdef NON_MATCHING
    if (work->state != NULL)
        work->state(work);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	ldr r1, [r0, #0x36c]
	cmp r1, #0
	ldmeqia sp!, {r3, pc}
	blx r1
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Returns TRUE while the message is on the screen, waiting for a button or to be closed.
NONMATCH_FUNC BOOL ConfirmDialog__IsOpen(ConfirmDialog *work)
{
#ifdef NON_MATCHING
    if (work->state == ConfirmDialog__State_WaitButtons)
        return TRUE;

    if (work->state == ConfirmDialog__State_WaitClose)
        return TRUE;

    return FALSE;
#else
    // clang-format off
	ldr r1, [r0, #0x36c]
	ldr r0, =ConfirmDialog__State_WaitButtons
	cmp r0, r1
	moveq r0, #1
	bxeq lr
	ldr r0, =ConfirmDialog__State_WaitClose
	cmp r0, r1
	moveq r0, #1
	movne r0, #0
	bx lr
// clang-format on
#endif
}

// Returns TRUE when there is no dialog on the screen.
NONMATCH_FUNC BOOL ConfirmDialog__IsClosed(ConfirmDialog *work)
{
#ifdef NON_MATCHING
    return work->state == NULL;
#else
    // clang-format off
	ldr r0, [r0, #0x36c]
	cmp r0, #0
	moveq r0, #1
	movne r0, #0
	bx lr
// clang-format on
#endif
}

// Asks a dialog to go away, with no button chosen.
NONMATCH_FUNC void ConfirmDialog__Close(ConfirmDialog *work)
{
#ifdef NON_MATCHING
    if (ConfirmDialog__HasButtons(work))
        ConfirmButtons__Close(&work->buttons);

    work->flags |= CONFIRMDIALOG_FLAG_CLOSE;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl ConfirmDialog__HasButtons
	cmp r0, #0
	beq _02065488
	mov r0, r4
	bl ConfirmButtons__Close
_02065488:
	ldr r0, [r4, #0x37c]
	orr r0, r0, #1
	str r0, [r4, #0x37c]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Returns the button that was chosen.
NONMATCH_FUNC ConfirmButtonsSelection ConfirmDialog__GetSelection(ConfirmDialog *work)
{
#ifdef NON_MATCHING
    return ConfirmButtons__GetSelection(&work->buttons);
#else
    // clang-format off
	ldr ip, =ConfirmButtons__GetSelection
	bx ip
// clang-format on
#endif
}

// Changes what the dialog does in the next frame.
NONMATCH_FUNC void ConfirmDialog__SetState(ConfirmDialog *work, ConfirmDialogState state)
{
#ifdef NON_MATCHING
    work->state = state;
    work->timer = 0;
#else
    // clang-format off
	str r1, [r0, #0x36c]
	mov r1, #0
	str r1, [r0, #0x378]
	bx lr
// clang-format on
#endif
}

// Starts to open the window.
NONMATCH_FUNC void ConfirmDialog__State_StartOpening(ConfirmDialog *work)
{
#ifdef NON_MATCHING
    FontWindowAnimator__InitAnimation(&work->fontWindowAnimator, FONTWINDOWANIMATOR_ANIM_OPEN_CENTER, DIALOG_ANIM_DURATION, 0, 0);
    FontWindowAnimator__StartAnimating(&work->fontWindowAnimator);
    ConfirmDialog__SetState(work, ConfirmDialog__State_Opening);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #4
	mov r4, r0
	mov r3, #0
	add r0, r4, #0x308
	mov r1, #1
	mov r2, #0xa
	str r3, [sp]
	bl FontWindowAnimator__InitAnimation
	add r0, r4, #0x308
	bl FontWindowAnimator__StartAnimating
	ldr r1, =ConfirmDialog__State_Opening
	mov r0, r4
	bl ConfirmDialog__SetState
	add sp, sp, #4
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Opens the window, and loads its text meanwhile.
NONMATCH_FUNC void ConfirmDialog__State_Opening(ConfirmDialog *work)
{
#ifdef NON_MATCHING
    FontWindowAnimator__ProcessWindowAnim(&work->fontWindowAnimator);
    FontAnimator__LoadCharacters(&work->fontAnimator, TEXT_CHARACTERS_PER_CALL);
    FontWindowAnimator__Draw(&work->fontWindowAnimator);

    if (FontWindowAnimator__IsFinishedAnimating(&work->fontWindowAnimator) && FontAnimator__IsLastDialog(&work->fontAnimator))
    {
        if (ConfirmDialog__IsAskedToClose(work))
            ConfirmDialog__SetState(work, ConfirmDialog__State_StartClosing);
        else
            ConfirmDialog__SetState(work, ConfirmDialog__State_Opened);
    }
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x308
	bl FontWindowAnimator__ProcessWindowAnim
	add r0, r4, #0x244
	mov r1, #4
	bl FontAnimator__LoadCharacters
	add r0, r4, #0x308
	bl FontWindowAnimator__Draw
	add r0, r4, #0x308
	bl FontWindowAnimator__IsFinishedAnimating
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	add r0, r4, #0x244
	bl FontAnimator__IsLastDialog
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	bl ConfirmDialog__IsAskedToClose
	cmp r0, #0
	beq _0206555C
	ldr r1, =ConfirmDialog__State_StartClosing
	mov r0, r4
	bl ConfirmDialog__SetState
	ldmia sp!, {r4, pc}
_0206555C:
	ldr r1, =ConfirmDialog__State_Opened
	mov r0, r4
	bl ConfirmDialog__SetState
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Shows the text for the first time.
NONMATCH_FUNC void ConfirmDialog__State_Opened(ConfirmDialog *work)
{
#ifdef NON_MATCHING
    FontAnimator__Draw(&work->fontAnimator);
    FontWindowAnimator__Draw(&work->fontWindowAnimator);

    if (ConfirmDialog__HasButtons(work))
        ConfirmDialog__SetState(work, ConfirmDialog__State_WaitButtons);
    else
        ConfirmDialog__SetState(work, ConfirmDialog__State_WaitClose);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x244
	bl FontAnimator__Draw
	add r0, r4, #0x308
	bl FontWindowAnimator__Draw
	mov r0, r4
	bl ConfirmDialog__HasButtons
	cmp r0, #0
	beq _020655AC
	ldr r1, =ConfirmDialog__State_WaitButtons
	mov r0, r4
	bl ConfirmDialog__SetState
	ldmia sp!, {r4, pc}
_020655AC:
	ldr r1, =ConfirmDialog__State_WaitClose
	mov r0, r4
	bl ConfirmDialog__SetState
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Waits for the buttons to go away.
NONMATCH_FUNC void ConfirmDialog__State_WaitButtons(ConfirmDialog *work)
{
#ifdef NON_MATCHING
    ConfirmButtons__Process(&work->buttons);
    FontAnimator__Draw(&work->fontAnimator);
    FontWindowAnimator__Draw(&work->fontWindowAnimator);

    if (ConfirmButtons__IsClosed(&work->buttons))
        ConfirmDialog__SetState(work, ConfirmDialog__State_StartClosing);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl ConfirmButtons__Process
	add r0, r4, #0x244
	bl FontAnimator__Draw
	add r0, r4, #0x308
	bl FontWindowAnimator__Draw
	mov r0, r4
	bl ConfirmButtons__IsClosed
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	ldr r1, =ConfirmDialog__State_StartClosing
	mov r0, r4
	bl ConfirmDialog__SetState
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// With no buttons, waits for ConfirmDialog__Close.
NONMATCH_FUNC void ConfirmDialog__State_WaitClose(ConfirmDialog *work)
{
#ifdef NON_MATCHING
    FontAnimator__Draw(&work->fontAnimator);
    FontWindowAnimator__Draw(&work->fontWindowAnimator);

    if (ConfirmDialog__IsAskedToClose(work))
        ConfirmDialog__SetState(work, ConfirmDialog__State_StartClosing);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x244
	bl FontAnimator__Draw
	add r0, r4, #0x308
	bl FontWindowAnimator__Draw
	mov r0, r4
	bl ConfirmDialog__IsAskedToClose
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	ldr r1, =ConfirmDialog__State_StartClosing
	mov r0, r4
	bl ConfirmDialog__SetState
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Starts to close the window.
NONMATCH_FUNC void ConfirmDialog__State_StartClosing(ConfirmDialog *work)
{
#ifdef NON_MATCHING
    FontAnimator__Draw(&work->fontAnimator);
    FontWindowAnimator__Draw(&work->fontWindowAnimator);
    FontAnimator__ClearPixels(&work->fontAnimator);

    FontWindowAnimator__InitAnimation(&work->fontWindowAnimator, FONTWINDOWANIMATOR_ANIM_CLOSE_CENTER, DIALOG_ANIM_DURATION, 0, 0);
    FontWindowAnimator__StartAnimating(&work->fontWindowAnimator);
    ConfirmDialog__SetState(work, ConfirmDialog__State_Closing);
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #4
	mov r4, r0
	add r0, r4, #0x244
	bl FontAnimator__Draw
	add r0, r4, #0x308
	bl FontWindowAnimator__Draw
	add r0, r4, #0x244
	bl FontAnimator__ClearPixels
	mov r3, #0
	str r3, [sp]
	add r0, r4, #0x308
	mov r1, #4
	mov r2, #0xa
	bl FontWindowAnimator__InitAnimation
	add r0, r4, #0x308
	bl FontWindowAnimator__StartAnimating
	mov r0, r4
	ldr r1, =ConfirmDialog__State_Closing
	bl ConfirmDialog__SetState
	add sp, sp, #4
	ldmia sp!, {r3, r4, pc}
// clang-format on
#endif
}

// Closes the window.
NONMATCH_FUNC void ConfirmDialog__State_Closing(ConfirmDialog *work)
{
#ifdef NON_MATCHING
    FontWindowAnimator__Draw(&work->fontWindowAnimator);
    FontWindowAnimator__ProcessWindowAnim(&work->fontWindowAnimator);

    if (FontWindowAnimator__IsFinishedAnimating(&work->fontWindowAnimator))
        ConfirmDialog__SetState(work, NULL);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	add r0, r4, #0x308
	bl FontWindowAnimator__Draw
	add r0, r4, #0x308
	bl FontWindowAnimator__ProcessWindowAnim
	add r0, r4, #0x308
	bl FontWindowAnimator__IsFinishedAnimating
	cmp r0, #0
	ldmeqia sp!, {r4, pc}
	mov r0, r4
	mov r1, #0
	bl ConfirmDialog__SetState
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Returns TRUE after ConfirmDialog__Close.
NONMATCH_FUNC BOOL ConfirmDialog__IsAskedToClose(ConfirmDialog *work)
{
#ifdef NON_MATCHING
    return (work->flags & CONFIRMDIALOG_FLAG_CLOSE) != 0;
#else
    // clang-format off
	ldr r0, [r0, #0x37c]
	tst r0, #1
	movne r0, #1
	moveq r0, #0
	bx lr
// clang-format on
#endif
}

// Returns TRUE if the dialog has buttons.
NONMATCH_FUNC BOOL ConfirmDialog__HasButtons(ConfirmDialog *work)
{
#ifdef NON_MATCHING
    return work->type != CONFIRMBUTTONS_TYPE_NONE;
#else
    // clang-format off
	ldr r0, [r0, #0x374]
	cmp r0, #3
	bne _020656FC
	mov r0, #0
	bx lr
_020656FC:
	mov r0, #1
	bx lr
// clang-format on
#endif
}
