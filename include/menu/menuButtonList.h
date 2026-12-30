#ifndef RUSH_MENUBUTTONLIST_H
#define RUSH_MENUBUTTONLIST_H

#include <game/graphics/sprite.h>
#include <game/input/padInput.h>
#include <game/input/touchField.h>
#include <game/system/task.h>

#ifdef __cplusplus
extern "C"
{
#endif

// A column of buttons that comes from below, to choose one with the pad or the touch screen

// --------------------
// CONSTANTS
// --------------------

#define MENUBUTTONLIST_BUTTON_MAX 5

// --------------------
// ENUMS
// --------------------

enum MenuButtonListState_
{
    MENUBUTTONLIST_STATE_INACTIVE,
    MENUBUTTONLIST_STATE_OPENING,
    MENUBUTTONLIST_STATE_OPENED, // the player chooses
    MENUBUTTONLIST_STATE_CHOSEN, // the chosen button is shown for a while
    MENUBUTTONLIST_STATE_CLOSING,
};
typedef s32 MenuButtonListState;

enum MenuButtonListFlags_
{
    MENUBUTTONLIST_FLAG_NONE      = 0,
    MENUBUTTONLIST_FLAG_OPEN_NOW  = 1 << 0, // without the slide
    MENUBUTTONLIST_FLAG_CLOSE_NOW = 1 << 1,
};
typedef u32 MenuButtonListFlags;

// what a MenuButtonListCallback is called for
enum MenuButtonListEvent_
{
    MENUBUTTONLIST_EVENT_OPENED,
    MENUBUTTONLIST_EVENT_CHOSEN,
    MENUBUTTONLIST_EVENT_CHOICE_SHOWN, // the list is about to close
    MENUBUTTONLIST_EVENT_BACK,
    MENUBUTTONLIST_EVENT_CLOSED_CHOSEN, // closed after a button was chosen
    MENUBUTTONLIST_EVENT_CLOSED_BACK,   // closed after going back
    MENUBUTTONLIST_EVENT_MOVED,         // another button was selected

    MENUBUTTONLIST_EVENT_NONE = 8,
};
typedef s32 MenuButtonListEvent;

// what a MenuButtonCallback is called for
enum MenuButtonEvent_
{
    MENUBUTTON_EVENT_SELECTED,
    MENUBUTTON_EVENT_UNSELECTED,
    MENUBUTTON_EVENT_CHOSEN,
    MENUBUTTON_EVENT_CHOICE_SHOWN,
    MENUBUTTON_EVENT_CLOSED,
    MENUBUTTON_EVENT_ANIMATE_START,
    MENUBUTTON_EVENT_ANIMATE_END,
};
typedef s32 MenuButtonEvent;

enum MenuButtonListSprite_
{
    MENUBUTTONLIST_SPRITE_BACKGROUND, // behind everything, where it was put
    MENUBUTTONLIST_SPRITE_CURSOR,     // over the selected button, only while the player chooses
    MENUBUTTONLIST_SPRITE_SHADOW,     // behind the selected button

    MENUBUTTONLIST_SPRITE_COUNT,
};
typedef u32 MenuButtonListSprite;

// --------------------
// STRUCTS
// --------------------

struct MenuButtonList_;
struct MenuButton_;

typedef void (*MenuButtonListCallback)(MenuButtonListEvent event, struct MenuButtonList_ *work, void *arg);
typedef void (*MenuButtonCallback)(MenuButtonEvent event, struct MenuButton_ *button, void *arg);

// a sprite that goes with a button or with the list
typedef struct MenuButtonSprite_
{
    BOOL active;
    AnimatorSprite animator;
    Vec2Fx16 offset; // from its button
} MenuButtonSprite;

typedef struct MenuButton_
{
    TouchArea touchArea;
    AnimatorSprite animator;
    u16 animSelected;
    u16 animIdle;
    u16 animChosen;
    Vec2Fx16 pos; // where it stays once the list is open
    struct MenuButtonList_ *list;
    MenuButtonCallback callback;
    void *callbackArg;
    MenuButtonSprite movingSprite; // moves with it when it is selected
    MenuButtonSprite stillSprite;  // stays in its place
    Task *slideTask;
} MenuButton;

typedef struct MenuButtonList_
{
    MenuButton buttons[MENUBUTTONLIST_BUTTON_MAX];
    MenuButtonListState state;
    MenuButtonListFlags flags;
    BOOL useEngineB;
    u8 oamPriority;
    u8 oamOrder;        // the first of those it takes
    u8 slidePauseLevel; // of the tasks that move the buttons
    u8 slideGroup;
    u16 slidePriority;
    MenuButtonListCallback callback;
    void *callbackArg;
    MenuButtonListEvent result; // what it closes with
    u16 buttonCount;
    u16 selectedButton;
    s32 timer;
    fx16 openCurve;
    fx16 closeCurve;
    u16 slideDuration;
    u16 slideDelay;     // frames a button starts after the one before
    u16 chosenDuration; // frames the chosen button is shown
    TouchField touchField;
    u16 left; // where the buttons go
    u16 top;
    u16 right;
    u16 bottom;
    fx16 rise; // pixels the selected button is out of its place, up and left
    fx16 riseMax;
    fx16 riseSpeed;
    u32 chooseKeys;
    u32 backKeys;
    MenuButtonSprite sprites[MENUBUTTONLIST_SPRITE_COUNT];
} MenuButtonList;

// --------------------
// FUNCTIONS
// --------------------

void MenuButtonList__Init(MenuButtonList *work, BOOL useEngineB, u8 oamPriority, u8 oamOrder);
void MenuButtonList__Release(MenuButtonList *work);
void MenuButtonList__Open(MenuButtonList *work, MenuButtonListFlags flags, u16 selected, MenuButtonListCallback callback, void *arg);
void MenuButtonList__Cancel(MenuButtonList *work, MenuButtonListFlags flags);
void MenuButtonList__Process(MenuButtonList *work);
void MenuButtonList__Draw(MenuButtonList *work);
void MenuButtonList__SetArea(MenuButtonList *work, u16 left, u16 top, u16 right, u16 bottom);
u16 MenuButtonList__AddButton(MenuButtonList *work, void *file, u16 animSelected, u16 animIdle, u16 animChosen, u8 paletteRow, s16 touchLeft, s16 touchTop, s16 touchRight,
                              s16 touchBottom, MenuButtonCallback callback, void *arg);
void MenuButtonList__SetButtonMovingSprite(MenuButtonList *work, u16 id, void *file, u16 anim, u8 paletteRow, s16 x, s16 y);
void MenuButtonList__SetButtonStillSprite(MenuButtonList *work, u16 id, void *file, u16 anim, u8 paletteRow, s16 x, s16 y);
void MenuButtonList__RemoveButtons(MenuButtonList *work);
void MenuButtonList__SetSprite(MenuButtonList *work, MenuButtonListSprite id, void *file, u16 anim, u8 paletteRow, s16 x, s16 y);
void MenuButtonList__SetDefaultKeys(MenuButtonList *work);
void MenuButtonList__Close(MenuButtonList *work, MenuButtonListFlags flags);

#ifdef __cplusplus
}
#endif

#endif // RUSH_MENUBUTTONLIST_H
