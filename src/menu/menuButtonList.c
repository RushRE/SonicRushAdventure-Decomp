#include <menu/menuButtonList.h>
#include <menu/stageSelectMenu.h>
#include <game/graphics/spriteUnknown.h>
#include <game/input/touchInput.h>
#include <game/util/tweenTask.h>

// --------------------
// CONSTANTS
// --------------------

// the order of the sprites, from the list's first
#define ORDER_CURSOR            0
#define ORDER_BUTTON(id)        (2 * (id) + 2)
#define ORDER_BUTTON_SPRITE(id) (2 * (id) + 1)
#define ORDER_SHADOW            11
#define ORDER_BACKGROUND        12

#define SLIDE_DISTANCE HW_LCD_HEIGHT

#define DEFAULT_SLIDE_DURATION  12
#define DEFAULT_SLIDE_DELAY     3
#define DEFAULT_CHOSEN_DURATION 16
#define DEFAULT_TOP             9

// --------------------
// FUNCTION DECLS
// --------------------

static void MenuButtonList__TouchCallback_Button(TouchAreaResponse *response, TouchArea *area, void *userData);
static void MenuButtonList__TweenCallback_Opened(TweenTaskEvent event, TweenTask *tween, void *arg);
static void MenuButtonList__TweenCallback_Closed(TweenTaskEvent event, TweenTask *tween, void *arg);
static void MenuButtonList__TweenCallback_ButtonSlid(TweenTaskEvent event, TweenTask *tween, void *arg);
static void MenuButtonList__ChooseButton(MenuButtonList *work);
static void MenuButtonList__GoBack(MenuButtonList *work);

// --------------------
// INLINE FUNCTIONS
// --------------------

#ifdef NON_MATCHING
RUSH_INLINE void CallButton(MenuButtonEvent event, MenuButton *button)
{
    if (button->callback != NULL)
        button->callback(event, button, button->callbackArg);
}

RUSH_INLINE void CallList(MenuButtonListEvent event, MenuButtonList *work)
{
    if (work->callback != NULL)
        work->callback(event, work, work->callbackArg);
}

RUSH_INLINE void ReleaseSprite(MenuButtonSprite *sprite)
{
    if (sprite->active)
    {
        AnimatorSprite__Release(&sprite->animator);
        sprite->active = FALSE;
    }
}

RUSH_INLINE void AnimateSprite(MenuButtonSprite *sprite)
{
    if (sprite->active)
        AnimatorSprite__ProcessAnimationFast(&sprite->animator);
}

// Loads a sprite that goes with a button or with the list
RUSH_INLINE void SetSprite(MenuButtonList *work, MenuButtonSprite *sprite, void *file, u16 anim, u8 paletteRow, u8 oamOrder, s16 x, s16 y)
{
    sprite->active = TRUE;

    u32 spriteSize = SpriteUnknown__GetSpriteSizeFromAnim(file, work->useEngineB, anim);
    SpriteUnknown__InitAnimator(&sprite->animator, file, anim, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_DISABLE_LOOPING, work->useEngineB, spriteSize, paletteRow,
                                work->oamPriority, oamOrder);

    sprite->offset.x = x;
    sprite->offset.y = y;
}
#endif

// --------------------
// FUNCTIONS
// --------------------

#include <nitro/code16.h>
NONMATCH_FUNC void MenuButtonList__Init(MenuButtonList *work, BOOL useEngineB, u8 oamPriority, u8 oamOrder)
{
#ifdef NON_MATCHING
    MI_CpuClear16(work, sizeof(*work));

    work->state          = MENUBUTTONLIST_STATE_INACTIVE;
    work->result         = MENUBUTTONLIST_EVENT_NONE;
    work->useEngineB     = useEngineB;
    work->oamPriority    = oamPriority;
    work->oamOrder       = oamOrder;
    work->openCurve      = FLOAT_TO_FX32(1.0);
    work->closeCurve     = -FLOAT_TO_FX32(1.0);
    work->slideDuration  = DEFAULT_SLIDE_DURATION;
    work->slideDelay     = DEFAULT_SLIDE_DELAY;
    work->chosenDuration = DEFAULT_CHOSEN_DURATION;
    work->riseMax        = FLOAT_TO_FX32(3.0);
    work->riseSpeed      = FLOAT_TO_FX32(0.5);
    work->chooseKeys     = PAD_BUTTON_A;
    work->backKeys       = PAD_BUTTON_B;

    TouchField__Init(&work->touchField);
    work->touchField.mode           = TOUCHFIELD_MODE_0;
    work->touchField.delayDuration1 = 0;
    work->touchField.rectSize2      = 0;

    work->left   = 0;
    work->top    = DEFAULT_TOP;
    work->right  = HW_LCD_WIDTH;
    work->bottom = HW_LCD_HEIGHT;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r5, r0
	mov r6, r2
	mov r4, r1
	ldr r2, =0x00000978
	mov r0, #0
	mov r1, r5
	mov r7, r3
	bl MIi_CpuClear16
	mov r0, #0x7d
	lsl r0, r0, #4
	mov r1, #0
	mov r2, r0
	str r1, [r5, r0]
	mov r1, #8
	add r2, #0x1c
	str r1, [r5, r2]
	mov r2, r0
	add r2, #8
	str r4, [r5, r2]
	mov r2, r0
	add r2, #0xc
	strb r6, [r5, r2]
	mov r2, r0
	add r2, #0xd
	strb r7, [r5, r2]
	lsl r2, r1, #9
	mov r1, r0
	add r1, #0x28
	strh r2, [r5, r1]
	mov r1, r0
	ldr r2, =0xFFFFF000
	add r1, #0x2a
	strh r2, [r5, r1]
	mov r1, r0
	mov r2, #0xc
	add r1, #0x2c
	strh r2, [r5, r1]
	mov r1, r0
	mov r2, #3
	add r1, #0x2e
	strh r2, [r5, r1]
	mov r3, #0x10
	lsl r1, r3, #7
	strh r3, [r5, r1]
	mov r1, r0
	lsl r2, r2, #0xc
	add r1, #0x56
	strh r2, [r5, r1]
	mov r1, r0
	lsl r2, r3, #7
	add r1, #0x58
	strh r2, [r5, r1]
	mov r1, r0
	mov r2, #1
	add r1, #0x5c
	str r2, [r5, r1]
	mov r1, r0
	add r0, #0x34
	mov r2, #2
	add r1, #0x60
	add r0, r5, r0
	str r2, [r5, r1]
	bl TouchField__Init
	mov r1, #0x81
	lsl r1, r1, #4
	mov r2, #0
	str r2, [r5, r1]
	add r0, r1, #4
	strb r2, [r5, r0]
	add r0, r1, #6
	strb r2, [r5, r0]
	mov r0, r1
	add r0, #0xc
	strh r2, [r5, r0]
	mov r0, r1
	mov r2, #9
	add r0, #0xe
	strh r2, [r5, r0]
	mov r0, r1
	add r2, #0xf7
	add r0, #0x10
	strh r2, [r5, r0]
	mov r0, #0xc0
	add r1, #0x12
	strh r0, [r5, r1]
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void MenuButtonList__Release(MenuButtonList *work)
{
#ifdef NON_MATCHING
    work->state = MENUBUTTONLIST_STATE_INACTIVE;
    MenuButtonList__RemoveButtons(work);

    for (u32 i = 0; i < MENUBUTTONLIST_SPRITE_COUNT; i++)
    {
        ReleaseSprite(&work->sprites[i]);
    }
#else
    // clang-format off
	push {r4, r5, r6, lr}
	mov r1, #0x7d
	mov r4, r0
	mov r2, #0
	lsl r1, r1, #4
	str r2, [r4, r1]
	bl MenuButtonList__RemoveButtons
	ldr r0, =0x00000834
	add r5, r4, r0
	ldr r0, =0x00000978
	add r4, r4, r0
	cmp r5, r4
	beq _02169B6E
	mov r6, #0
_02169B5A:
	ldr r0, [r5, #0]
	cmp r0, #0
	beq _02169B68
	add r0, r5, #4
	bl AnimatorSprite__Release
	str r6, [r5]
_02169B68:
	add r5, #0x6c
	cmp r5, r4
	bne _02169B5A
_02169B6E:
	pop {r4, r5, r6, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Puts the buttons in their area, the same space between them, and brings them from below.
NONMATCH_FUNC void MenuButtonList__Open(MenuButtonList *work, MenuButtonListFlags flags, u16 selected, MenuButtonListCallback callback, void *arg)
{
#ifdef NON_MATCHING
    work->flags          = flags;
    work->selectedButton = selected;

    MenuButton *end    = &work->buttons[work->buttonCount];
    s32 middle         = (work->right - work->left) / 2;
    s32 height         = work->bottom - work->top;
    MenuButton *button = work->buttons;
    s32 i;

    //? with only one button the original divides 0 by 0, which gives 0 there: none of its menus has less than two
    for (i = 0; button != end; button++, i++)
    {
        button->pos.x = work->left + middle;
        button->pos.y = work->top + i * height / (work->buttonCount - 1);
    }

    if ((flags & MENUBUTTONLIST_FLAG_OPEN_NOW) != 0)
    {
        for (button = work->buttons; button != end; button++)
        {
            button->animator.pos.x = button->pos.x;
            button->animator.pos.y = button->pos.y;
        }

        work->state = MENUBUTTONLIST_STATE_OPENED;
    }
    else
    {
        for (i = 0, button = work->buttons; button != end; button++, i++)
        {
            button->animator.pos.x = button->pos.x;
            button->animator.pos.y = button->pos.y + SLIDE_DISTANCE;

            // the last one that arrives opens the list
            TweenTaskCallback tweenCallback = i + 1 == work->buttonCount ? MenuButtonList__TweenCallback_Opened : MenuButtonList__TweenCallback_ButtonSlid;

            button->slideTask = CreateTweenTask(&button->animator.pos.y, TWEENTASK_VALUE_SHORT, button->pos.y + SLIDE_DISTANCE, button->pos.y, i * work->slideDelay, work->slideDuration,
                                                TweenValue, work->openCurve, tweenCallback, button, work->slidePauseLevel, work->slidePriority, work->slideGroup);
        }

        work->state = MENUBUTTONLIST_STATE_OPENING;
    }

    work->result      = MENUBUTTONLIST_EVENT_OPENED;
    work->timer       = 0;
    work->callback    = callback;
    work->callbackArg = arg;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x38
	mov r5, r0
	ldr r0, =0x000007D4
	str r1, [sp, #0x24]
	str r1, [r5, r0]
	mov r1, r0
	add r1, #0x1e
	strh r2, [r5, r1]
	mov r1, r0
	add r1, #0x1c
	ldrh r2, [r5, r1]
	mov r1, #0x19
	lsl r1, r1, #4
	mul r1, r2
	add r7, r5, r1
	mov r1, r0
	add r1, #0x4c
	ldrh r2, [r5, r1]
	mov r1, r0
	add r1, #0x48
	ldrh r1, [r5, r1]
	str r3, [sp, #0x28]
	mov r4, r5
	sub r2, r2, r1
	lsr r1, r2, #0x1f
	add r1, r2, r1
	asr r1, r1, #1
	str r1, [sp, #0x30]
	mov r1, r0
	add r1, #0x4e
	add r0, #0x4a
	ldrh r1, [r5, r1]
	ldrh r0, [r5, r0]
	sub r0, r1, r0
	str r0, [sp, #0x34]
	mov r0, #0
	str r0, [sp, #0x2c]
	cmp r5, r7
	beq _02169C06
	mov r6, r0
_02169BCA:
	ldr r0, =0x0000081C
	ldrh r1, [r5, r0]
	ldr r0, [sp, #0x30]
	add r1, r1, r0
	mov r0, r4
	add r0, #0xa2
	strh r1, [r0]
	mov r1, #0x7f
	lsl r1, r1, #4
	ldrh r1, [r5, r1]
	mov r0, r6
	sub r1, r1, #1
	bl _s32_div_f
	ldr r1, =0x0000081E
	ldrh r1, [r5, r1]
	add r1, r1, r0
	mov r0, r4
	add r0, #0xa4
	strh r1, [r0]
	mov r0, #0x19
	lsl r0, r0, #4
	add r4, r4, r0
	ldr r0, [sp, #0x34]
	add r6, r6, r0
	ldr r0, [sp, #0x2c]
	add r0, r0, #1
	str r0, [sp, #0x2c]
	cmp r4, r7
	bne _02169BCA
_02169C06:
	ldr r0, [sp, #0x24]
	mov r1, #1
	tst r0, r1
	beq _02169C40
	mov r0, r5
	mov r1, #0
	cmp r5, r7
	beq _02169C36
	mov r6, #0xa4
	mov r3, r6
	add r3, #0xec
_02169C1C:
	mov r2, #0xa2
	ldrsh r4, [r0, r2]
	mov r2, r0
	add r2, #0x40
	strh r4, [r2]
	mov r2, r0
	ldrsh r4, [r0, r6]
	add r2, #0x42
	add r0, r0, r3
	strh r4, [r2]
	add r1, r1, #1
	cmp r0, r7
	bne _02169C1C
_02169C36:
	mov r0, #0x7d
	mov r1, #2
	lsl r0, r0, #4
	str r1, [r5, r0]
	b _02169CD0
_02169C40:
	mov r4, r5
	mov r6, #0
	cmp r5, r7
	beq _02169CC8
_02169C48:
	mov r0, #0xa2
	ldrsh r1, [r4, r0]
	mov r0, r4
	add r0, #0x40
	strh r1, [r0]
	mov r0, #0xa4
	ldrsh r1, [r4, r0]
	mov r0, r4
	add r0, #0x42
	add r1, #0xc0
	strh r1, [r0]
	mov r0, #0x7f
	lsl r0, r0, #4
	ldrh r0, [r5, r0]
	add r1, r6, #1
	cmp r1, r0
	bne _02169C6E
	ldr r2, =MenuButtonList__TweenCallback_Opened
	b _02169C70
_02169C6E:
	ldr r2, =MenuButtonList__TweenCallback_ButtonSlid
_02169C70:
	mov r0, #0xa4
	ldrsh r3, [r4, r0]
	ldr r0, =0x000007FE
	ldrh r0, [r5, r0]
	mov r1, r0
	mul r1, r6
	lsl r0, r1, #0x10
	lsr r0, r0, #0x10
	str r0, [sp]
	ldr r0, =0x000007FC
	mov r1, #2
	ldrh r0, [r5, r0]
	str r0, [sp, #4]
	ldr r0, =TweenValue
	str r0, [sp, #8]
	ldr r0, =0x000007F8
	ldrsh r0, [r5, r0]
	str r0, [sp, #0xc]
	str r2, [sp, #0x10]
	ldr r0, =0x000007DE
	str r4, [sp, #0x14]
	ldrb r0, [r5, r0]
	mov r2, r3
	add r2, #0xc0
	str r0, [sp, #0x18]
	mov r0, #0x7e
	lsl r0, r0, #4
	ldrh r0, [r5, r0]
	str r0, [sp, #0x1c]
	ldr r0, =0x000007DF
	ldrb r0, [r5, r0]
	str r0, [sp, #0x20]
	mov r0, r4
	add r0, #0x42
	bl CreateTweenTask
	mov r1, #0x63
	lsl r1, r1, #2
	str r0, [r4, r1]
	add r0, r1, #4
	add r4, r4, r0
	add r6, r6, #1
	cmp r4, r7
	bne _02169C48
_02169CC8:
	mov r0, #0x7d
	mov r1, #1
	lsl r0, r0, #4
	str r1, [r5, r0]
_02169CD0:
	ldr r1, =0x000007EC
	mov r2, #0
	mov r0, r1
	str r2, [r5, r1]
	add r0, #8
	str r2, [r5, r0]
	mov r2, r1
	ldr r0, [sp, #0x28]
	sub r2, #8
	str r0, [r5, r2]
	ldr r2, [sp, #0x50]
	sub r0, r1, #4
	str r2, [r5, r0]
	add sp, #0x38
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Closes the list as going back does, unless it is already closing.
NONMATCH_FUNC void MenuButtonList__Cancel(MenuButtonList *work, MenuButtonListFlags flags)
{
#ifdef NON_MATCHING
    MenuButtonList__Close(work, flags);

    if (work->result != MENUBUTTONLIST_EVENT_CLOSED_CHOSEN && work->result != MENUBUTTONLIST_EVENT_CLOSED_BACK)
    {
        work->result = MENUBUTTONLIST_EVENT_CLOSED_BACK;
        CallList(MENUBUTTONLIST_EVENT_BACK, work);
    }
#else
    // clang-format off
	push {r4, lr}
	mov r4, r0
	bl MenuButtonList__Close
	ldr r2, =0x000007EC
	ldr r0, [r4, r2]
	cmp r0, #4
	beq _02169D4C
	cmp r0, #5
	beq _02169D4C
	mov r0, #5
	str r0, [r4, r2]
	mov r0, r2
	sub r0, #8
	ldr r3, [r4, r0]
	cmp r3, #0
	beq _02169D4C
	sub r2, r2, #4
	ldr r2, [r4, r2]
	mov r0, #3
	mov r1, r4
	blx r3
_02169D4C:
	pop {r4, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void MenuButtonList__Process(MenuButtonList *work)
{
#ifdef NON_MATCHING
    if (work->state == MENUBUTTONLIST_STATE_INACTIVE)
        return;

    if (work->buttonCount != 0)
    {
        AnimateSprite(&work->sprites[MENUBUTTONLIST_SPRITE_BACKGROUND]);
        AnimateSprite(&work->sprites[MENUBUTTONLIST_SPRITE_SHADOW]);

        MenuButton *end = &work->buttons[work->buttonCount];
        for (MenuButton *button = work->buttons; button != end; button++)
        {
            AnimateSprite(&button->movingSprite);
            AnimateSprite(&button->stillSprite);

            CallButton(MENUBUTTON_EVENT_ANIMATE_START, button);
            AnimatorSprite__ProcessAnimationFast(&button->animator);
            CallButton(MENUBUTTON_EVENT_ANIMATE_END, button);
        }

        AnimateSprite(&work->sprites[MENUBUTTONLIST_SPRITE_CURSOR]);
    }

    switch (work->state)
    {
        case MENUBUTTONLIST_STATE_OPENING:
        case MENUBUTTONLIST_STATE_CLOSING:
            return;

        case MENUBUTTONLIST_STATE_CHOSEN:
            work->timer++;
            if (work->timer > work->chosenDuration)
            {
                CallList(MENUBUTTONLIST_EVENT_CHOICE_SHOWN, work);
                CallButton(MENUBUTTON_EVENT_CHOICE_SHOWN, &work->buttons[work->selectedButton]);
                MenuButtonList__Close(work, work->flags);
            }
            return;
    }

    if ((padInput.btnPress & work->chooseKeys) != 0)
    {
        MenuButtonList__ChooseButton(work);
        return;
    }

    if ((padInput.btnPress & work->backKeys) != 0)
    {
        MenuButtonList__GoBack(work);
        return;
    }

    u16 previous = work->selectedButton;
    if (!TOUCH_HAS_ON(touchInput.flags) && !TOUCH_HAS_PREV(touchInput.flags))
    {
        if ((padInput.btnPressRepeat & PAD_KEY_UP) != 0)
        {
            work->selectedButton--;
            if (previous == 0)
                work->selectedButton = work->buttonCount - 1;
        }
        else if ((padInput.btnPressRepeat & PAD_KEY_DOWN) != 0)
        {
            work->selectedButton++;
            if (work->selectedButton >= work->buttonCount)
                work->selectedButton = 0;
        }
    }

    TouchField__Process(&work->touchField);

    if (previous != work->selectedButton)
    {
        MenuButton *button = &work->buttons[work->selectedButton];
        AnimatorSprite__SetAnimation(&button->animator, button->animSelected);
        AnimatorSprite__ProcessAnimationFast(&button->animator);
        CallButton(MENUBUTTON_EVENT_SELECTED, button);

        button = &work->buttons[previous];
        AnimatorSprite__SetAnimation(&button->animator, button->animIdle);
        AnimatorSprite__ProcessAnimationFast(&button->animator);
        CallButton(MENUBUTTON_EVENT_UNSELECTED, button);

        work->rise = 0;
        CallList(MENUBUTTONLIST_EVENT_MOVED, work);
    }
    else if (work->rise < work->riseMax)
    {
        work->rise += work->riseSpeed;
        if (work->rise > work->riseMax)
            work->rise = work->riseMax;
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r1, #0x7d
	mov r5, r0
	lsl r1, r1, #4
	ldr r0, [r5, r1]
	cmp r0, #0
	bne _02169D64
	b _0216A00C
_02169D64:
	mov r0, r1
	add r0, #0x20
	ldrh r0, [r5, r0]
	cmp r0, #0
	beq _02169E38
	mov r0, r1
	add r0, #0x64
	add r1, #0x64
	add r2, r5, r0
	ldr r0, [r5, r1]
	cmp r0, #0
	beq _02169D86
	mov r1, #0
	add r0, r2, #4
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
_02169D86:
	ldr r0, =0x0000090C
	add r1, r5, r0
	ldr r0, [r1, #0]
	cmp r0, #0
	beq _02169D9A
	add r0, r1, #4
	mov r1, #0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
_02169D9A:
	mov r0, #0x7f
	lsl r0, r0, #4
	ldrh r1, [r5, r0]
	mov r0, #0x19
	lsl r0, r0, #4
	mul r0, r1
	add r6, r5, r0
	mov r4, r5
	cmp r5, r6
	beq _02169E22
	mov r7, #0x12
	lsl r7, r7, #4
_02169DB2:
	mov r0, r4
	add r0, #0xb4
	ldr r0, [r0, #0]
	mov r1, r4
	add r1, #0xb4
	cmp r0, #0
	beq _02169DCA
	add r0, r1, #4
	mov r1, #0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
_02169DCA:
	mov r0, #0x12
	lsl r0, r0, #4
	add r1, r4, r0
	ldr r0, [r4, r7]
	cmp r0, #0
	beq _02169DE0
	add r0, r1, #4
	mov r1, #0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
_02169DE0:
	mov r0, r4
	add r0, #0xac
	ldr r3, [r0, #0]
	cmp r3, #0
	beq _02169DF6
	mov r2, r4
	add r2, #0xb0
	ldr r2, [r2, #0]
	mov r0, #5
	mov r1, r4
	blx r3
_02169DF6:
	mov r0, r4
	mov r1, #0
	add r0, #0x38
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	mov r0, r4
	add r0, #0xac
	ldr r3, [r0, #0]
	cmp r3, #0
	beq _02169E18
	mov r2, r4
	add r2, #0xb0
	ldr r2, [r2, #0]
	mov r0, #6
	mov r1, r4
	blx r3
_02169E18:
	mov r0, #0x19
	lsl r0, r0, #4
	add r4, r4, r0
	cmp r4, r6
	bne _02169DB2
_02169E22:
	mov r0, #0x8a
	lsl r0, r0, #4
	add r1, r5, r0
	ldr r0, [r1, #0]
	cmp r0, #0
	beq _02169E38
	add r0, r1, #4
	mov r1, #0
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
_02169E38:
	mov r2, #0x7d
	lsl r2, r2, #4
	ldr r0, [r5, r2]
	cmp r0, #1
	beq _02169E6A
	cmp r0, #3
	beq _02169E4C
	cmp r0, #4
	bne _02169EAE
	pop {r3, r4, r5, r6, r7, pc}
_02169E4C:
	mov r0, r2
	add r0, #0x24
	ldr r0, [r5, r0]
	add r1, r0, #1
	mov r0, r2
	add r0, #0x24
	str r1, [r5, r0]
	mov r0, r2
	add r0, #0x30
	ldrh r1, [r5, r0]
	mov r0, r2
	add r0, #0x24
	ldr r0, [r5, r0]
	cmp r1, r0
	blt _02169E6C
_02169E6A:
	b _0216A00C
_02169E6C:
	mov r0, r2
	add r0, #0x14
	ldr r3, [r5, r0]
	cmp r3, #0
	beq _02169E80
	add r2, #0x18
	ldr r2, [r5, r2]
	mov r0, #2
	mov r1, r5
	blx r3
_02169E80:
	ldr r0, =0x000007F2
	ldrh r1, [r5, r0]
	mov r0, #0x19
	lsl r0, r0, #4
	mov r2, r1
	mul r2, r0
	add r0, r5, r2
	add r0, #0xac
	ldr r3, [r0, #0]
	cmp r3, #0
	beq _02169EA2
	add r1, r5, r2
	add r2, r5, r2
	add r2, #0xb0
	ldr r2, [r2, #0]
	mov r0, #3
	blx r3
_02169EA2:
	ldr r1, =0x000007D4
	mov r0, r5
	ldr r1, [r5, r1]
	bl MenuButtonList__Close
	pop {r3, r4, r5, r6, r7, pc}
_02169EAE:
	ldr r0, =padInput
	mov r3, r2
	add r3, #0x5c
	ldrh r1, [r0, #4]
	ldr r3, [r5, r3]
	tst r3, r1
	beq _02169EC4
	mov r0, r5
	bl MenuButtonList__ChooseButton
	pop {r3, r4, r5, r6, r7, pc}
_02169EC4:
	mov r3, r2
	add r3, #0x60
	ldr r3, [r5, r3]
	tst r1, r3
	beq _02169ED6
	mov r0, r5
	bl MenuButtonList__GoBack
	pop {r3, r4, r5, r6, r7, pc}
_02169ED6:
	mov r1, r2
	add r1, #0x22
	ldrh r6, [r5, r1]
	ldr r1, =touchInput
	ldrh r3, [r1, #0x12]
	mov r1, #3
	tst r1, r3
	bne _02169F38
	ldrh r1, [r0, #8]
	mov r0, #0x40
	tst r0, r1
	beq _02169F0E
	mov r0, r2
	add r0, #0x22
	ldrh r0, [r5, r0]
	sub r1, r0, #1
	mov r0, r2
	add r0, #0x22
	strh r1, [r5, r0]
	cmp r6, #0
	bne _02169F38
	mov r0, r2
	add r0, #0x20
	ldrh r0, [r5, r0]
	add r2, #0x22
	sub r0, r0, #1
	strh r0, [r5, r2]
	b _02169F38
_02169F0E:
	mov r0, #0x80
	tst r0, r1
	beq _02169F38
	mov r0, r2
	add r0, #0x22
	ldrh r0, [r5, r0]
	add r1, r0, #1
	mov r0, r2
	add r0, #0x22
	strh r1, [r5, r0]
	mov r0, r2
	add r0, #0x20
	ldrh r1, [r5, r0]
	mov r0, r2
	add r0, #0x22
	ldrh r0, [r5, r0]
	cmp r1, r0
	bhi _02169F38
	mov r0, #0
	add r2, #0x22
	strh r0, [r5, r2]
_02169F38:
	ldr r0, =0x00000804
	add r0, r5, r0
	bl TouchField__Process
	ldr r0, =0x000007F2
	ldrh r1, [r5, r0]
	cmp r6, r1
	beq _02169FD4
	mov r0, #0x19
	lsl r0, r0, #4
	mov r4, r1
	mul r4, r0
	add r1, r5, r4
	add r1, #0x9c
	add r0, r5, r4
	ldrh r1, [r1, #0]
	add r0, #0x38
	bl AnimatorSprite__SetAnimation
	add r0, r5, r4
	mov r1, #0
	add r0, #0x38
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r0, r5, r4
	add r0, #0xac
	ldr r3, [r0, #0]
	cmp r3, #0
	beq _02169F80
	add r1, r5, r4
	mov r2, r1
	add r2, #0xb0
	ldr r2, [r2, #0]
	mov r0, #0
	blx r3
_02169F80:
	mov r0, #0x19
	lsl r0, r0, #4
	mov r4, r6
	mul r4, r0
	add r1, r5, r4
	add r1, #0x9e
	add r0, r5, r4
	ldrh r1, [r1, #0]
	add r0, #0x38
	bl AnimatorSprite__SetAnimation
	add r0, r5, r4
	mov r1, #0
	add r0, #0x38
	mov r2, r1
	bl AnimatorSprite__ProcessAnimation
	add r0, r5, r4
	add r0, #0xac
	ldr r3, [r0, #0]
	cmp r3, #0
	beq _02169FB8
	add r1, r5, r4
	mov r2, r1
	add r2, #0xb0
	ldr r2, [r2, #0]
	mov r0, #1
	blx r3
_02169FB8:
	ldr r2, =0x00000824
	mov r0, #0
	strh r0, [r5, r2]
	mov r0, r2
	sub r0, #0x40
	ldr r3, [r5, r0]
	cmp r3, #0
	beq _0216A00C
	sub r2, #0x3c
	ldr r2, [r5, r2]
	mov r0, #6
	mov r1, r5
	blx r3
	pop {r3, r4, r5, r6, r7, pc}
_02169FD4:
	mov r1, r0
	add r1, #0x32
	ldrsh r2, [r5, r1]
	mov r1, r0
	add r1, #0x34
	ldrsh r1, [r5, r1]
	cmp r2, r1
	bge _0216A00C
	mov r1, r0
	add r1, #0x32
	ldrsh r2, [r5, r1]
	mov r1, r0
	add r1, #0x36
	ldrsh r1, [r5, r1]
	add r2, r2, r1
	mov r1, r0
	add r1, #0x32
	strh r2, [r5, r1]
	mov r1, r0
	add r1, #0x34
	ldrsh r2, [r5, r1]
	mov r1, r0
	add r1, #0x32
	ldrsh r1, [r5, r1]
	cmp r2, r1
	bge _0216A00C
	add r0, #0x32
	strh r2, [r5, r0]
_0216A00C:
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void MenuButtonList__Draw(MenuButtonList *work)
{
#ifdef NON_MATCHING
    if (work->state == MENUBUTTONLIST_STATE_INACTIVE || work->buttonCount == 0)
        return;

    MenuButton *selected = &work->buttons[work->selectedButton];

    MenuButtonSprite *sprite = &work->sprites[MENUBUTTONLIST_SPRITE_BACKGROUND];
    if (sprite->active)
        AnimatorSprite__DrawFrame(&sprite->animator);

    MenuButton *end = &work->buttons[work->buttonCount];
    for (MenuButton *button = work->buttons; button != end; button++)
    {
        s32 rise = selected == button ? FX32_TO_WHOLE(work->rise) : 0;

        if (work->state == MENUBUTTONLIST_STATE_OPENED || work->state == MENUBUTTONLIST_STATE_CHOSEN)
        {
            button->animator.pos.x = button->pos.x - rise;
            button->animator.pos.y = button->pos.y - rise;
        }
        AnimatorSprite__DrawFrame(&button->animator);

        sprite = &button->movingSprite;
        if (sprite->active)
        {
            sprite->animator.pos.x = button->animator.pos.x + sprite->offset.x;
            sprite->animator.pos.y = button->animator.pos.y + sprite->offset.y;
            AnimatorSprite__DrawFrame(&sprite->animator);
        }

        sprite = &button->stillSprite;
        if (sprite->active)
        {
            sprite->animator.pos.x = button->animator.pos.x + rise + sprite->offset.x;
            sprite->animator.pos.y = button->animator.pos.y + rise + sprite->offset.y;
            AnimatorSprite__DrawFrame(&sprite->animator);
        }
    }

    switch (work->state)
    {
        case MENUBUTTONLIST_STATE_OPENED:
            sprite = &work->sprites[MENUBUTTONLIST_SPRITE_CURSOR];
            if (sprite->active)
            {
                sprite->animator.pos.x = selected->pos.x + sprite->offset.x;
                sprite->animator.pos.y = selected->pos.y + sprite->offset.y;
                AnimatorSprite__DrawFrame(&sprite->animator);
            }
            // fallthrough

        case MENUBUTTONLIST_STATE_CHOSEN:
        case MENUBUTTONLIST_STATE_CLOSING:
            sprite = &work->sprites[MENUBUTTONLIST_SPRITE_SHADOW];
            if (sprite->active)
            {
                s32 rise = FX32_TO_WHOLE(work->rise);

                sprite->animator.pos.x = selected->animator.pos.x + rise + sprite->offset.x;
                sprite->animator.pos.y = selected->animator.pos.y + rise + sprite->offset.y;
                AnimatorSprite__DrawFrame(&sprite->animator);
            }
            break;
    }
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r1, #0x7d
	mov r6, r0
	lsl r1, r1, #4
	ldr r0, [r6, r1]
	cmp r0, #0
	bne _0216A03C
	b _0216A1AE
_0216A03C:
	mov r0, r1
	add r0, #0x20
	ldrh r0, [r6, r0]
	cmp r0, #0
	bne _0216A048
	b _0216A1AE
_0216A048:
	mov r0, r1
	add r0, #0x22
	ldrh r2, [r6, r0]
	mov r0, #0x19
	lsl r0, r0, #4
	mul r0, r2
	add r7, r6, r0
	mov r0, r1
	add r0, #0x64
	add r1, #0x64
	add r2, r6, r0
	ldr r0, [r6, r1]
	cmp r0, #0
	beq _0216A06A
	add r0, r2, #4
	bl AnimatorSprite__DrawFrame
_0216A06A:
	mov r0, #0x7f
	lsl r0, r0, #4
	ldrh r1, [r6, r0]
	mov r0, #0x19
	lsl r0, r0, #4
	mul r0, r1
	add r0, r6, r0
	str r0, [sp]
	mov r4, r6
	cmp r6, r0
	beq _0216A13C
_0216A080:
	cmp r7, r4
	bne _0216A08C
	ldr r0, =0x00000824
	ldrsh r0, [r6, r0]
	asr r5, r0, #0xc
	b _0216A08E
_0216A08C:
	mov r5, #0
_0216A08E:
	mov r0, #0x7d
	lsl r0, r0, #4
	ldr r0, [r6, r0]
	cmp r0, #2
	beq _0216A09C
	cmp r0, #3
	bne _0216A0CE
_0216A09C:
	cmp r7, r4
	bne _0216A0BA
	mov r0, #0xa2
	ldrsh r0, [r4, r0]
	sub r1, r0, r5
	mov r0, r4
	add r0, #0x40
	strh r1, [r0]
	mov r0, #0xa4
	ldrsh r0, [r4, r0]
	sub r1, r0, r5
	mov r0, r4
	add r0, #0x42
	strh r1, [r0]
	b _0216A0CE
_0216A0BA:
	mov r0, #0xa2
	ldrsh r1, [r4, r0]
	mov r0, r4
	add r0, #0x40
	strh r1, [r0]
	mov r0, #0xa4
	ldrsh r1, [r4, r0]
	mov r0, r4
	add r0, #0x42
	strh r1, [r0]
_0216A0CE:
	mov r0, r4
	add r0, #0x38
	bl AnimatorSprite__DrawFrame
	mov r0, r4
	add r0, #0xb4
	mov r1, r4
	ldr r0, [r0, #0]
	add r1, #0xb4
	cmp r0, #0
	beq _0216A102
	mov r0, #0x40
	mov r2, #0x68
	ldrsh r0, [r4, r0]
	ldrsh r2, [r1, r2]
	add r0, r0, r2
	strh r0, [r1, #0xc]
	mov r0, #0x42
	mov r2, #0x6a
	ldrsh r0, [r4, r0]
	ldrsh r2, [r1, r2]
	add r0, r0, r2
	strh r0, [r1, #0xe]
	add r0, r1, #4
	bl AnimatorSprite__DrawFrame
_0216A102:
	mov r0, #0x12
	lsl r0, r0, #4
	add r1, r4, r0
	ldr r0, [r4, r0]
	cmp r0, #0
	beq _0216A130
	mov r2, #0x40
	mov r0, #0x68
	ldrsh r2, [r4, r2]
	ldrsh r0, [r1, r0]
	add r2, r2, r5
	add r0, r0, r2
	strh r0, [r1, #0xc]
	mov r2, #0x42
	mov r0, #0x6a
	ldrsh r2, [r4, r2]
	ldrsh r0, [r1, r0]
	add r2, r2, r5
	add r0, r0, r2
	strh r0, [r1, #0xe]
	add r0, r1, #4
	bl AnimatorSprite__DrawFrame
_0216A130:
	mov r0, #0x19
	lsl r0, r0, #4
	add r4, r4, r0
	ldr r0, [sp]
	cmp r4, r0
	bne _0216A080
_0216A13C:
	mov r1, #0x7d
	lsl r1, r1, #4
	ldr r0, [r6, r1]
	cmp r0, #2
	beq _0216A150
	cmp r0, #3
	beq _0216A17C
	cmp r0, #4
	beq _0216A17C
	pop {r3, r4, r5, r6, r7, pc}
_0216A150:
	mov r0, r1
	add r1, #0xd0
	add r0, #0xd0
	ldr r1, [r6, r1]
	add r0, r6, r0
	cmp r1, #0
	beq _0216A17C
	mov r1, #0xa2
	ldrsh r2, [r7, r1]
	mov r1, #0x68
	ldrsh r1, [r0, r1]
	add r1, r2, r1
	strh r1, [r0, #0xc]
	mov r1, #0xa4
	ldrsh r2, [r7, r1]
	mov r1, #0x6a
	ldrsh r1, [r0, r1]
	add r1, r2, r1
	strh r1, [r0, #0xe]
	add r0, r0, #4
	bl AnimatorSprite__DrawFrame
_0216A17C:
	ldr r0, =0x0000090C
	add r1, r6, r0
	ldr r2, [r1, #0]
	cmp r2, #0
	beq _0216A1AE
	sub r0, #0xe8
	mov r2, #0x68
	ldrsh r0, [r6, r0]
	ldrsh r3, [r1, r2]
	mov r2, #0x40
	ldrsh r2, [r7, r2]
	asr r0, r0, #0xc
	add r2, r2, r0
	add r2, r3, r2
	strh r2, [r1, #0xc]
	mov r2, #0x6a
	ldrsh r3, [r1, r2]
	mov r2, #0x42
	ldrsh r2, [r7, r2]
	add r0, r2, r0
	add r0, r3, r0
	strh r0, [r1, #0xe]
	add r0, r1, #4
	bl AnimatorSprite__DrawFrame
_0216A1AE:
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Where the buttons go: the first one at its top, the last one at its bottom.
NONMATCH_FUNC void MenuButtonList__SetArea(MenuButtonList *work, u16 left, u16 top, u16 right, u16 bottom)
{
#ifdef NON_MATCHING
    work->left   = left;
    work->top    = top;
    work->right  = right;
    work->bottom = bottom;
#else
    // clang-format off
	push {r3, r4}
	ldr r4, =0x0000081C
	strh r1, [r0, r4]
	add r1, r4, #2
	strh r2, [r0, r1]
	add r1, r4, #4
	strh r3, [r0, r1]
	ldr r1, =0xFFFFFFF8
	add r1, sp
	ldrh r2, [r1, #0x10]
	add r1, r4, #6
	strh r2, [r0, r1]
	pop {r3, r4}
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Gives the button's number.
NONMATCH_FUNC u16 MenuButtonList__AddButton(MenuButtonList *work, void *file, u16 animSelected, u16 animIdle, u16 animChosen, u8 paletteRow, s16 touchLeft, s16 touchTop, s16 touchRight,
                              s16 touchBottom, MenuButtonCallback callback, void *arg)
{
#ifdef NON_MATCHING
    MenuButton *button = &work->buttons[work->buttonCount];

    button->animSelected = animSelected;
    button->animIdle     = animIdle;
    button->animChosen   = animChosen;
    button->list         = work;
    button->callback     = callback;
    button->callbackArg  = arg;

    u32 spriteSize = StageSelectMenu__GetSpriteSizeFromAnims(file, work->useEngineB, animSelected, animIdle, animChosen, -1);
    SpriteUnknown__InitAnimator(&button->animator, file, animIdle, ANIMATOR_FLAG_DISABLE_SCREEN_BOUNDS_CHECK | ANIMATOR_FLAG_DISABLE_LOOPING, work->useEngineB, spriteSize, paletteRow,
                                work->oamPriority, work->oamOrder + ORDER_BUTTON(work->buttonCount));

    TouchField__InitAreaSprite(&button->touchArea, &button->animator, 0, 0, MenuButtonList__TouchCallback_Button, work);

    HitboxRect hitbox;
    hitbox.left   = touchLeft;
    hitbox.top    = touchTop;
    hitbox.right  = touchRight;
    hitbox.bottom = touchBottom;
    TouchField__SetAreaHitbox(&button->touchArea, &hitbox);
    TouchField__AddArea(&work->touchField, &button->touchArea, TOUCHAREA_PRIORITY_FIRST);

    return work->buttonCount++;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x24
	str r1, [sp, #0x14]
	mov r1, #0x7f
	mov r5, r0
	str r3, [sp, #0x18]
	lsl r1, r1, #4
	ldrh r6, [r5, r1]
	mov r0, #0x19
	lsl r0, r0, #4
	mov r4, r6
	mul r4, r0
	add r0, r5, r4
	add r0, #0x9c
	strh r2, [r0]
	add r6, r5, r4
	ldr r0, [sp, #0x18]
	add r6, #0x9e
	strh r0, [r6]
	add r0, sp, #0x28
	ldrh r6, [r0, #0x10]
	add r0, r5, r4
	add r0, #0xa0
	strh r6, [r0]
	add r0, r5, r4
	add r0, #0xa8
	str r5, [r0]
	add r7, r5, r4
	ldr r0, [sp, #0x50]
	add r7, #0xac
	str r0, [r7]
	add r7, r5, r4
	ldr r0, [sp, #0x54]
	add r7, #0xb0
	str r0, [r7]
	mov r0, #0
	str r6, [sp]
	mvn r0, r0
	str r0, [sp, #4]
	sub r1, #0x18
	ldr r0, [sp, #0x14]
	ldr r1, [r5, r1]
	bl StageSelectMenu__GetSpriteSizeFromAnims
	ldr r3, =0x000007D8
	ldr r1, [r5, r3]
	str r1, [sp]
	str r0, [sp, #4]
	add r0, sp, #0x28
	ldrb r0, [r0, #0x14]
	str r0, [sp, #8]
	add r0, r3, #4
	ldrb r0, [r5, r0]
	str r0, [sp, #0xc]
	add r0, r3, #5
	ldrb r1, [r5, r0]
	mov r0, r3
	add r0, #0x18
	ldrh r0, [r5, r0]
	add r3, #0x2c
	lsl r0, r0, #1
	add r0, r1, r0
	add r0, r0, #2
	lsl r0, r0, #0x18
	lsr r0, r0, #0x18
	str r0, [sp, #0x10]
	add r0, r5, r4
	ldr r1, [sp, #0x14]
	ldr r2, [sp, #0x18]
	add r0, #0x38
	bl SpriteUnknown__InitAnimator
	ldr r0, =MenuButtonList__TouchCallback_Button
	mov r2, #0
	str r0, [sp]
	add r0, r5, r4
	mov r1, r0
	add r1, #0x38
	mov r3, r2
	str r5, [sp, #4]
	bl TouchField__InitAreaSprite
	add r0, sp, #0x28
	mov r1, #0x18
	ldrsh r1, [r0, r1]
	add r2, sp, #0x1c
	strh r1, [r2]
	mov r1, #0x1c
	ldrsh r1, [r0, r1]
	strh r1, [r2, #2]
	mov r1, #0x20
	ldrsh r1, [r0, r1]
	strh r1, [r2, #4]
	mov r1, #0x24
	ldrsh r0, [r0, r1]
	add r1, sp, #0x1c
	strh r0, [r2, #6]
	add r0, r5, r4
	bl TouchField__SetAreaHitbox
	ldr r0, =0x00000804
	ldr r2, =0x0000FFFF
	add r0, r5, r0
	add r1, r5, r4
	bl TouchField__AddArea
	mov r1, #0x7f
	lsl r1, r1, #4
	ldrh r0, [r5, r1]
	add r2, r0, #1
	strh r2, [r5, r1]
	add sp, #0x24
	pop {r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void MenuButtonList__SetButtonMovingSprite(MenuButtonList *work, u16 id, void *file, u16 anim, u8 paletteRow, s16 x, s16 y)
{
#ifdef NON_MATCHING
    SetSprite(work, &work->buttons[id].movingSprite, file, anim, paletteRow, work->oamOrder + ORDER_BUTTON_SPRITE(id), x, y);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x18
	mov r5, r0
	mov r0, #0x19
	mov r6, r1
	lsl r0, r0, #4
	mul r0, r6
	add r4, r5, r0
	add r0, r5, r0
	str r3, [sp, #0x14]
	mov r1, #1
	add r0, #0xb4
	str r1, [r0]
	mov r7, r2
	ldr r1, =0x000007D8
	ldr r2, [sp, #0x14]
	ldr r1, [r5, r1]
	mov r0, r7
	add r4, #0xb4
	bl SpriteUnknown__GetSpriteSizeFromAnim
	ldr r3, =0x000007D8
	ldr r1, [r5, r3]
	str r1, [sp]
	str r0, [sp, #4]
	add r0, sp, #0x20
	ldrb r0, [r0, #0x10]
	str r0, [sp, #8]
	add r0, r3, #4
	ldrb r0, [r5, r0]
	str r0, [sp, #0xc]
	add r0, r3, #5
	ldrb r1, [r5, r0]
	lsl r0, r6, #1
	add r3, #0x2c
	add r0, r1, r0
	add r0, r0, #1
	lsl r0, r0, #0x18
	lsr r0, r0, #0x18
	str r0, [sp, #0x10]
	ldr r2, [sp, #0x14]
	add r0, r4, #4
	mov r1, r7
	bl SpriteUnknown__InitAnimator
	add r1, sp, #0x20
	mov r0, #0x14
	ldrsh r2, [r1, r0]
	mov r0, r4
	add r0, #0x68
	strh r2, [r0]
	mov r0, #0x18
	ldrsh r0, [r1, r0]
	add r4, #0x6a
	strh r0, [r4]
	add sp, #0x18
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void MenuButtonList__SetButtonStillSprite(MenuButtonList *work, u16 id, void *file, u16 anim, u8 paletteRow, s16 x, s16 y)
{
#ifdef NON_MATCHING
    SetSprite(work, &work->buttons[id].stillSprite, file, anim, paletteRow, work->oamOrder + ORDER_BUTTON_SPRITE(id), x, y);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x18
	mov r7, r2
	mov r2, #0x19
	mov r6, r1
	mov r5, r0
	lsl r2, r2, #4
	mov r0, r6
	mul r0, r2
	mov r1, r2
	add r0, r5, r0
	sub r1, #0x70
	add r4, r0, r1
	str r3, [sp, #0x14]
	mov r1, #1
	sub r2, #0x70
	str r1, [r0, r2]
	ldr r1, =0x000007D8
	ldr r2, [sp, #0x14]
	ldr r1, [r5, r1]
	mov r0, r7
	bl SpriteUnknown__GetSpriteSizeFromAnim
	ldr r3, =0x000007D8
	ldr r1, [r5, r3]
	str r1, [sp]
	str r0, [sp, #4]
	add r0, sp, #0x20
	ldrb r0, [r0, #0x10]
	str r0, [sp, #8]
	add r0, r3, #4
	ldrb r0, [r5, r0]
	str r0, [sp, #0xc]
	add r0, r3, #5
	ldrb r1, [r5, r0]
	lsl r0, r6, #1
	add r3, #0x2c
	add r0, r1, r0
	add r0, r0, #1
	lsl r0, r0, #0x18
	lsr r0, r0, #0x18
	str r0, [sp, #0x10]
	ldr r2, [sp, #0x14]
	add r0, r4, #4
	mov r1, r7
	bl SpriteUnknown__InitAnimator
	add r1, sp, #0x20
	mov r0, #0x14
	ldrsh r2, [r1, r0]
	mov r0, r4
	add r0, #0x68
	strh r2, [r0]
	mov r0, #0x18
	ldrsh r0, [r1, r0]
	add r4, #0x6a
	strh r0, [r4]
	add sp, #0x18
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void MenuButtonList__RemoveButtons(MenuButtonList *work)
{
#ifdef NON_MATCHING
    if (work->buttonCount == 0)
        return;

    MenuButton *end = &work->buttons[work->buttonCount];
    for (MenuButton *button = work->buttons; button != end; button++)
    {
        button->list = NULL;

        if (button->slideTask != NULL)
        {
            DestroyTask(button->slideTask);
            button->slideTask = NULL;
        }

        TouchField__RemoveArea(&work->touchField, &button->touchArea);
        ReleaseSprite(&button->movingSprite);
        ReleaseSprite(&button->stillSprite);
        AnimatorSprite__Release(&button->animator);
    }

    work->buttonCount    = 0;
    work->selectedButton = 0;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r6, r0
	mov r0, #0x7f
	lsl r0, r0, #4
	ldrh r1, [r6, r0]
	cmp r1, #0
	beq _0216A454
	mov r0, #0x19
	lsl r0, r0, #4
	mul r0, r1
	add r7, r6, r0
	mov r4, r6
	cmp r6, r7
	beq _0216A448
_0216A3E0:
	mov r1, r4
	add r1, #0xa8
	mov r0, #0
	str r0, [r1]
	mov r0, #0x63
	lsl r0, r0, #2
	ldr r0, [r4, r0]
	cmp r0, #0
	beq _0216A3FE
	bl DestroyTask
	mov r0, #0x63
	mov r1, #0
	lsl r0, r0, #2
	str r1, [r4, r0]
_0216A3FE:
	ldr r0, =0x00000804
	mov r1, r4
	add r0, r6, r0
	bl TouchField__RemoveArea
	mov r0, r4
	add r0, #0xb4
	mov r5, r4
	ldr r0, [r0, #0]
	add r5, #0xb4
	cmp r0, #0
	beq _0216A420
	add r0, r5, #4
	bl AnimatorSprite__Release
	mov r0, #0
	str r0, [r5]
_0216A420:
	mov r0, #0x12
	lsl r0, r0, #4
	add r5, r4, r0
	ldr r0, [r4, r0]
	cmp r0, #0
	beq _0216A436
	add r0, r5, #4
	bl AnimatorSprite__Release
	mov r0, #0
	str r0, [r5]
_0216A436:
	mov r0, r4
	add r0, #0x38
	bl AnimatorSprite__Release
	mov r0, #0x19
	lsl r0, r0, #4
	add r4, r4, r0
	cmp r4, r7
	bne _0216A3E0
_0216A448:
	mov r0, #0x7f
	mov r1, #0
	lsl r0, r0, #4
	strh r1, [r6, r0]
	add r0, r0, #2
	strh r1, [r6, r0]
_0216A454:
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void MenuButtonList__SetSprite(MenuButtonList *work, MenuButtonListSprite id, void *file, u16 anim, u8 paletteRow, s16 x, s16 y)
{
#ifdef NON_MATCHING
    u8 oamOrder; // without a value for another number, as in the original

    switch (id)
    {
        case MENUBUTTONLIST_SPRITE_BACKGROUND:
            oamOrder = work->oamOrder + ORDER_BACKGROUND;
            break;

        case MENUBUTTONLIST_SPRITE_CURSOR:
            oamOrder = work->oamOrder + ORDER_CURSOR;
            break;

        case MENUBUTTONLIST_SPRITE_SHADOW:
            oamOrder = work->oamOrder + ORDER_SHADOW;
            break;
    }

    SetSprite(work, &work->sprites[id], file, anim, paletteRow, oamOrder, x, y);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x18
	mov r7, r2
	mov r5, r0
	str r3, [sp, #0x14]
	ldr r2, =0x00000834
	mov r0, r1
	mov r3, #0x6c
	add r1, r5, r2
	mul r3, r0
	add r4, r1, r3
	cmp r0, #0
	beq _0216A480
	cmp r0, #1
	beq _0216A48C
	cmp r0, #2
	beq _0216A492
	b _0216A49C
_0216A480:
	sub r2, #0x57
	ldrb r0, [r5, r2]
	add r0, #0xc
	lsl r0, r0, #0x18
	lsr r6, r0, #0x18
	b _0216A49C
_0216A48C:
	sub r2, #0x57
	ldrb r6, [r5, r2]
	b _0216A49C
_0216A492:
	sub r2, #0x57
	ldrb r0, [r5, r2]
	add r0, #0xb
	lsl r0, r0, #0x18
	lsr r6, r0, #0x18
_0216A49C:
	mov r0, #1
	str r0, [r4]
	ldr r1, =0x000007D8
	ldr r2, [sp, #0x14]
	ldr r1, [r5, r1]
	mov r0, r7
	bl SpriteUnknown__GetSpriteSizeFromAnim
	ldr r3, =0x000007D8
	ldr r1, [r5, r3]
	str r1, [sp]
	str r0, [sp, #4]
	add r0, sp, #0x20
	ldrb r0, [r0, #0x10]
	mov r1, r7
	str r0, [sp, #8]
	add r0, r3, #4
	ldrb r0, [r5, r0]
	add r3, #0x2c
	str r0, [sp, #0xc]
	str r6, [sp, #0x10]
	ldr r2, [sp, #0x14]
	add r0, r4, #4
	bl SpriteUnknown__InitAnimator
	add r1, sp, #0x20
	mov r0, #0x14
	ldrsh r2, [r1, r0]
	mov r0, r4
	add r0, #0x68
	strh r2, [r0]
	mov r0, #0x18
	ldrsh r0, [r1, r0]
	add r4, #0x6a
	strh r0, [r4]
	add sp, #0x18
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void MenuButtonList__SetDefaultKeys(MenuButtonList *work)
{
#ifdef NON_MATCHING
    work->chooseKeys = PAD_BUTTON_A;
    work->backKeys   = PAD_BUTTON_B;
#else
    // clang-format off
	ldr r1, =0x0000082C
	mov r2, #1
	str r2, [r0, r1]
	mov r2, #2
	add r1, r1, #4
	str r2, [r0, r1]
	bx lr
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
// Takes the buttons below, the last one first. The callback is called with the list's result once they are out.
NONMATCH_FUNC void MenuButtonList__Close(MenuButtonList *work, MenuButtonListFlags flags)
{
#ifdef NON_MATCHING
    MenuButton *selected = &work->buttons[work->selectedButton];
    MenuButton *end      = &work->buttons[work->buttonCount];
    MenuButton *button   = work->buttons;

    if ((flags & MENUBUTTONLIST_FLAG_CLOSE_NOW) != 0)
    {
        for (; button != end; button++)
        {
            button->animator.pos.x = button->pos.x;
            button->animator.pos.y = button->pos.y + SLIDE_DISTANCE;
        }

        work->state = MENUBUTTONLIST_STATE_INACTIVE;
        return;
    }

    for (s32 i = 0; button != end; button++, i++)
    {
        s32 rise = selected == button ? FX32_TO_WHOLE(work->rise) : 0;

        button->animator.pos.x = button->pos.x - rise;
        button->animator.pos.y = button->pos.y - rise;

        // the first one is the last to go
        TweenTaskCallback tweenCallback = i == 0 ? MenuButtonList__TweenCallback_Closed : MenuButtonList__TweenCallback_ButtonSlid;

        button->slideTask = CreateTweenTask(&button->animator.pos.y, TWEENTASK_VALUE_SHORT, button->animator.pos.y, button->animator.pos.y + SLIDE_DISTANCE,
                                            (work->buttonCount - 1 - i) * work->slideDelay, work->slideDuration, TweenValue, work->closeCurve, tweenCallback, button,
                                            work->slidePauseLevel, work->slidePriority, work->slideGroup);
    }

    work->state = MENUBUTTONLIST_STATE_CLOSING;
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	sub sp, #0x28
	mov r5, r0
	mov r0, #0x7f
	lsl r0, r0, #4
	ldrh r3, [r5, r0]
	add r0, r0, #2
	mov r2, #0x19
	ldrh r0, [r5, r0]
	lsl r2, r2, #4
	mov r4, r3
	mul r4, r2
	mul r2, r0
	add r0, r5, r2
	str r0, [sp, #0x24]
	mov r0, #2
	add r7, r5, r4
	tst r0, r1
	beq _0216A560
	mov r1, r5
	mov r2, #0
	cmp r5, r7
	beq _0216A554
	mov r4, #0xa4
	mov r0, r4
	add r0, #0xec
_0216A538:
	mov r3, #0xa2
	ldrsh r6, [r1, r3]
	mov r3, r1
	add r3, #0x40
	strh r6, [r3]
	ldrsh r6, [r1, r4]
	mov r3, r1
	add r3, #0x42
	add r6, #0xc0
	add r1, r1, r0
	strh r6, [r3]
	add r2, r2, #1
	cmp r1, r7
	bne _0216A538
_0216A554:
	mov r0, #0x7d
	mov r1, #0
	lsl r0, r0, #4
	add sp, #0x28
	str r1, [r5, r0]
	pop {r3, r4, r5, r6, r7, pc}
_0216A560:
	mov r4, r5
	mov r6, #0
	cmp r5, r7
	beq _0216A604
_0216A568:
	ldr r0, [sp, #0x24]
	cmp r0, r4
	bne _0216A588
	ldr r0, =0x00000824
	mov r1, #0xa2
	ldrsh r0, [r5, r0]
	ldrsh r1, [r4, r1]
	asr r0, r0, #0xc
	sub r2, r1, r0
	mov r1, r4
	add r1, #0x40
	strh r2, [r1]
	mov r1, #0xa4
	ldrsh r1, [r4, r1]
	sub r1, r1, r0
	b _0216A596
_0216A588:
	mov r0, #0xa2
	ldrsh r1, [r4, r0]
	mov r0, r4
	add r0, #0x40
	strh r1, [r0]
	mov r0, #0xa4
	ldrsh r1, [r4, r0]
_0216A596:
	mov r0, r4
	add r0, #0x42
	strh r1, [r0]
	cmp r6, #0
	bne _0216A5A4
	ldr r0, =MenuButtonList__TweenCallback_Closed
	b _0216A5A6
_0216A5A4:
	ldr r0, =MenuButtonList__TweenCallback_ButtonSlid
_0216A5A6:
	mov r1, #0x42
	ldrsh r3, [r4, r1]
	ldr r1, =0x000007FE
	ldrh r2, [r5, r1]
	sub r1, #0xe
	ldrh r1, [r5, r1]
	sub r1, r1, #1
	sub r1, r1, r6
	mul r1, r2
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
	str r1, [sp]
	ldr r1, =0x000007FC
	mov r2, r3
	ldrh r1, [r5, r1]
	add r3, #0xc0
	str r1, [sp, #4]
	ldr r1, =TweenValue
	str r1, [sp, #8]
	ldr r1, =0x000007FA
	ldrsh r1, [r5, r1]
	str r1, [sp, #0xc]
	str r0, [sp, #0x10]
	ldr r0, =0x000007DE
	str r4, [sp, #0x14]
	ldrb r0, [r5, r0]
	mov r1, #2
	str r0, [sp, #0x18]
	mov r0, #0x7e
	lsl r0, r0, #4
	ldrh r0, [r5, r0]
	str r0, [sp, #0x1c]
	ldr r0, =0x000007DF
	ldrb r0, [r5, r0]
	str r0, [sp, #0x20]
	mov r0, r4
	add r0, #0x42
	bl CreateTweenTask
	mov r1, #0x63
	lsl r1, r1, #2
	str r0, [r4, r1]
	add r0, r1, #4
	add r4, r4, r0
	add r6, r6, #1
	cmp r4, r7
	bne _0216A568
_0216A604:
	mov r0, #0x7d
	mov r1, #4
	lsl r0, r0, #4
	str r1, [r5, r0]
	add sp, #0x28
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void MenuButtonList__TouchCallback_Button(TouchAreaResponse *response, TouchArea *area, void *userData)
{
#ifdef NON_MATCHING
    MenuButtonList *work = (MenuButtonList *)userData;

    switch (response->flags)
    {
        case TOUCHAREA_RESPONSE_40000:
            MenuButtonList__ChooseButton(work);
            // fallthrough

        case TOUCHAREA_RESPONSE_ENTERED_AREA_ALT:
            work->selectedButton = ((s32)area - (s32)work->buttons) / (s32)sizeof(MenuButton);
            break;
    }
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r1
	ldr r1, [r0, #0]
	mov r0, #1
	lsl r0, r0, #0x12
	mov r4, r2
	cmp r1, r0
	beq _0216A64C
	lsl r0, r0, #4
	cmp r1, r0
	beq _0216A652
	pop {r3, r4, r5, pc}
_0216A64C:
	mov r0, r4
	bl MenuButtonList__ChooseButton
_0216A652:
	mov r1, #0x19
	sub r0, r5, r4
	lsl r1, r1, #4
	bl _s32_div_f
	ldr r1, =0x000007F2
	strh r0, [r4, r1]
	pop {r3, r4, r5, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void MenuButtonList__TweenCallback_Opened(TweenTaskEvent event, TweenTask *tween, void *arg)
{
#ifdef NON_MATCHING
    MenuButtonList *work = ((MenuButton *)arg)->list;

    if (event == TWEENTASK_EVENT_DESTROY_SENT)
    {
        MenuButton *button = &work->buttons[work->selectedButton];
        AnimatorSprite__SetAnimation(&button->animator, button->animSelected);
        CallButton(MENUBUTTON_EVENT_SELECTED, button);

        work->rise  = 0;
        work->state = MENUBUTTONLIST_STATE_OPENED;
        work->timer = 0;
        CallList(MENUBUTTONLIST_EVENT_OPENED, work);
    }

    MenuButtonList__TweenCallback_ButtonSlid(event, tween, arg);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	str r2, [sp]
	add r2, #0xa8
	mov r6, r0
	mov r7, r1
	ldr r5, [r2, #0]
	cmp r6, #5
	bne _0216A6CE
	ldr r0, =0x000007F2
	ldrh r1, [r5, r0]
	mov r0, #0x19
	lsl r0, r0, #4
	mov r4, r1
	mul r4, r0
	add r1, r5, r4
	add r1, #0x9c
	ldrh r1, [r1, #0]
	add r0, r5, r4
	add r0, #0x38
	bl AnimatorSprite__SetAnimation
	add r0, r5, r4
	add r0, #0xac
	ldr r3, [r0, #0]
	cmp r3, #0
	beq _0216A6A8
	add r1, r5, r4
	mov r2, r1
	add r2, #0xb0
	ldr r2, [r2, #0]
	mov r0, #0
	blx r3
_0216A6A8:
	ldr r2, =0x00000824
	mov r0, #0
	mov r1, r2
	strh r0, [r5, r2]
	mov r3, #2
	sub r1, #0x54
	str r3, [r5, r1]
	mov r1, r2
	sub r1, #0x30
	str r0, [r5, r1]
	mov r1, r2
	sub r1, #0x40
	ldr r3, [r5, r1]
	cmp r3, #0
	beq _0216A6CE
	sub r2, #0x3c
	ldr r2, [r5, r2]
	mov r1, r5
	blx r3
_0216A6CE:
	ldr r2, [sp]
	mov r0, r6
	mov r1, r7
	bl MenuButtonList__TweenCallback_ButtonSlid
	pop {r3, r4, r5, r6, r7, pc}
	nop
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void MenuButtonList__TweenCallback_Closed(TweenTaskEvent event, TweenTask *tween, void *arg)
{
#ifdef NON_MATCHING
    MenuButtonList *work = ((MenuButton *)arg)->list;

    if (event == TWEENTASK_EVENT_DESTROY_SENT)
    {
        MenuButton *button = &work->buttons[work->selectedButton];
        if (work->result != MENUBUTTONLIST_EVENT_CLOSED_BACK)
            CallButton(MENUBUTTON_EVENT_CLOSED, button);

        work->state = MENUBUTTONLIST_STATE_INACTIVE;
        work->timer = 0;
        CallList(work->result, work);
    }

    MenuButtonList__TweenCallback_ButtonSlid(event, tween, arg);
#else
    // clang-format off
	push {r3, r4, r5, r6, r7, lr}
	mov r7, r2
	mov r5, r0
	mov r0, r7
	add r0, #0xa8
	mov r6, r1
	ldr r4, [r0, #0]
	cmp r5, #5
	bne _0216A744
	ldr r1, =0x000007F2
	mov r2, #0x19
	ldrh r0, [r4, r1]
	lsl r2, r2, #4
	mul r2, r0
	sub r0, r1, #6
	ldr r0, [r4, r0]
	cmp r0, #5
	beq _0216A71E
	add r0, r4, r2
	add r0, #0xac
	ldr r3, [r0, #0]
	cmp r3, #0
	beq _0216A71E
	add r1, r4, r2
	add r2, r4, r2
	add r2, #0xb0
	ldr r2, [r2, #0]
	mov r0, #4
	blx r3
_0216A71E:
	mov r2, #0x7d
	lsl r2, r2, #4
	mov r1, #0
	mov r0, r2
	str r1, [r4, r2]
	add r0, #0x24
	str r1, [r4, r0]
	mov r0, r2
	add r0, #0x14
	ldr r3, [r4, r0]
	cmp r3, #0
	beq _0216A744
	mov r0, r2
	add r0, #0x1c
	add r2, #0x18
	ldr r0, [r4, r0]
	ldr r2, [r4, r2]
	mov r1, r4
	blx r3
_0216A744:
	mov r0, r5
	mov r1, r6
	mov r2, r7
	bl MenuButtonList__TweenCallback_ButtonSlid
	pop {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void MenuButtonList__TweenCallback_ButtonSlid(TweenTaskEvent event, TweenTask *tween, void *arg)
{
#ifdef NON_MATCHING
    MenuButton *button = (MenuButton *)arg;

    if (event == TWEENTASK_EVENT_DESTROY_SENT)
        button->slideTask = NULL;
#else
    // clang-format off
	cmp r0, #5
	bne _0216A760
	mov r0, #0x63
	mov r1, #0
	lsl r0, r0, #2
	str r1, [r2, r0]
_0216A760:
	bx lr
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void MenuButtonList__ChooseButton(MenuButtonList *work)
{
#ifdef NON_MATCHING
    MenuButton *button = &work->buttons[work->selectedButton];
    AnimatorSprite__SetAnimation(&button->animator, button->animChosen);
    CallButton(MENUBUTTON_EVENT_CHOSEN, button);

    work->result = MENUBUTTONLIST_EVENT_CLOSED_CHOSEN;
    work->state  = MENUBUTTONLIST_STATE_CHOSEN;
    work->timer  = 0;
    CallList(MENUBUTTONLIST_EVENT_CHOSEN, work);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, =0x000007F2
	ldrh r1, [r5, r0]
	mov r0, #0x19
	lsl r0, r0, #4
	mov r4, r1
	mul r4, r0
	add r1, r5, r4
	add r1, #0xa0
	add r0, r5, r4
	ldrh r1, [r1, #0]
	add r0, #0x38
	bl AnimatorSprite__SetAnimation
	add r0, r5, r4
	add r0, #0xac
	ldr r3, [r0, #0]
	cmp r3, #0
	beq _0216A798
	add r1, r5, r4
	mov r2, r1
	add r2, #0xb0
	ldr r2, [r2, #0]
	mov r0, #2
	blx r3
_0216A798:
	ldr r2, =0x000007EC
	mov r0, #4
	str r0, [r5, r2]
	mov r0, r2
	mov r1, #3
	sub r0, #0x1c
	str r1, [r5, r0]
	mov r0, r2
	mov r1, #0
	add r0, #8
	str r1, [r5, r0]
	mov r0, r2
	sub r0, #8
	ldr r3, [r5, r0]
	cmp r3, #0
	beq _0216A7C2
	sub r2, r2, #4
	ldr r2, [r5, r2]
	mov r0, #1
	mov r1, r5
	blx r3
_0216A7C2:
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>

#include <nitro/code16.h>
NONMATCH_FUNC void MenuButtonList__GoBack(MenuButtonList *work)
{
#ifdef NON_MATCHING
    MenuButton *button = &work->buttons[work->selectedButton];
    AnimatorSprite__SetAnimation(&button->animator, button->animIdle);
    CallButton(MENUBUTTON_EVENT_UNSELECTED, button);

    work->rise = 0;
    MenuButtonList__Close(work, work->flags);

    work->result = MENUBUTTONLIST_EVENT_CLOSED_BACK;
    CallList(MENUBUTTONLIST_EVENT_BACK, work);
#else
    // clang-format off
	push {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, =0x000007F2
	ldrh r1, [r5, r0]
	mov r0, #0x19
	lsl r0, r0, #4
	mov r4, r1
	mul r4, r0
	add r1, r5, r4
	add r1, #0x9e
	add r0, r5, r4
	ldrh r1, [r1, #0]
	add r0, #0x38
	bl AnimatorSprite__SetAnimation
	add r0, r5, r4
	add r0, #0xac
	ldr r3, [r0, #0]
	cmp r3, #0
	beq _0216A800
	add r1, r5, r4
	mov r2, r1
	add r2, #0xb0
	ldr r2, [r2, #0]
	mov r0, #1
	blx r3
_0216A800:
	ldr r1, =0x00000824
	mov r0, #0
	strh r0, [r5, r1]
	sub r1, #0x50
	ldr r1, [r5, r1]
	mov r0, r5
	bl MenuButtonList__Close
	ldr r2, =0x000007EC
	mov r0, #5
	str r0, [r5, r2]
	mov r0, r2
	sub r0, #8
	ldr r3, [r5, r0]
	cmp r3, #0
	beq _0216A82A
	sub r2, r2, #4
	ldr r2, [r5, r2]
	mov r0, #3
	mov r1, r5
	blx r3
_0216A82A:
	pop {r3, r4, r5, pc}
// clang-format on
#endif
}
#include <nitro/codereset.h>
