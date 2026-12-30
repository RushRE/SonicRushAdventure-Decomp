#ifndef RUSH_CONFIRMDIALOG_H
#define RUSH_CONFIRMDIALOG_H

#include <game/system/task.h>
#include <game/input/touchField.h>
#include <game/graphics/sprite.h>
#include <game/text/fontAnimator.h>
#include <game/text/fontWindowAnimator.h>

// --------------------
// ENUMS
// --------------------

enum ConfirmButtonsType_
{
    CONFIRMBUTTONS_TYPE_YES_NO,
    CONFIRMBUTTONS_TYPE_OK,
    CONFIRMBUTTONS_TYPE_YES_NO_WIFI, // the icon of Nintendo Wi-Fi Connection is on the button of yes
    CONFIRMBUTTONS_TYPE_NONE,        // for a dialog: the message alone
    CONFIRMBUTTONS_TYPE_CLOSED,
};
typedef s32 ConfirmButtonsType;

enum ConfirmButtonsSelection_
{
    CONFIRMBUTTONS_SELECTION_YES,
    CONFIRMBUTTONS_SELECTION_NO,
    CONFIRMBUTTONS_SELECTION_OK,

    CONFIRMBUTTONS_SELECTION_NONE = 4,
};
typedef s32 ConfirmButtonsSelection;

enum ConfirmDialogFlags_
{
    CONFIRMDIALOG_FLAG_NONE  = 0,
    CONFIRMDIALOG_FLAG_CLOSE = 1 << 0, // it was asked to close
};
typedef u32 ConfirmDialogFlags;

// --------------------
// STRUCTS
// --------------------

// the buttons of yes and no, or the one of OK, for the pad and for the touch screen
typedef struct ConfirmButtons_ ConfirmButtons;

typedef void (*ConfirmButtonsState)(ConfirmButtons *work);

struct ConfirmButtons_
{
    u16 hoverID; // the button the cursor is on
    u16 timer;
    ConfirmButtonsType type;
    ConfirmButtonsSelection selection;
    TouchField touchField;
    TouchArea touchArea[2];
    AnimatorSprite aniButton[2];
    AnimatorSprite aniCursor;
    AnimatorSprite aniWifiIcon;
    BOOL useEngineB;
    Vec2Fx16 position;
    u16 paletteRow;
    u8 oamPriority;
    u8 oamOrder;
    GXRgb textColor; // 0: the one of the buttons' own palette
    void *sprButtons;
    void *sprCursor;
    void *sprWifiIcon;
    ConfirmButtonsState state;
};

// a window with a message, and its buttons under it
typedef struct ConfirmDialog_ ConfirmDialog;

typedef void (*ConfirmDialogState)(ConfirmDialog *work);

struct ConfirmDialog_
{
    ConfirmButtons buttons;
    FontAnimator fontAnimator;
    FontWindowAnimator fontWindowAnimator;
    ConfirmDialogState state;
    s16 x;
    s16 y;
    ConfirmButtonsType type;
    s32 timer; // unused: every state leaves it at 0
    ConfirmDialogFlags flags;
};

// --------------------
// FUNCTIONS
// --------------------

// ConfirmButtons
void ConfirmButtons__LoadAssets(ConfirmButtons *work);
void ConfirmButtons__Release(ConfirmButtons *work);
void ConfirmButtons__Open(ConfirmButtons *work, ConfirmButtonsType type, BOOL useEngineB, u16 paletteRow, u8 oamPriority, u8 oamOrder);
void ConfirmButtons__SetPosition(ConfirmButtons *work, s16 x, s16 y);
void ConfirmButtons__Process(ConfirmButtons *work);
BOOL ConfirmButtons__IsClosed(ConfirmButtons *work);
void ConfirmButtons__Close(ConfirmButtons *work);
ConfirmButtonsSelection ConfirmButtons__GetSelection(ConfirmButtons *work);

// its states
void ConfirmButtons__State_Init(ConfirmButtons *work);
void ConfirmButtons__State_StartYesNo(ConfirmButtons *work);
void ConfirmButtons__State_SelectYesNo(ConfirmButtons *work);
void ConfirmButtons__State_ShowYesNo(ConfirmButtons *work);
void ConfirmButtons__State_EndYesNo(ConfirmButtons *work);
void ConfirmButtons__State_StartOK(ConfirmButtons *work);
void ConfirmButtons__State_SelectOK(ConfirmButtons *work);
void ConfirmButtons__State_ShowOK(ConfirmButtons *work);
void ConfirmButtons__State_EndOK(ConfirmButtons *work);
void ConfirmButtons__State_Close(ConfirmButtons *work);
void ConfirmButtons__SetTextColor(ConfirmButtons *work);

// ConfirmDialog
void ConfirmDialog__Init(ConfirmDialog *work);
void ConfirmDialog__Release(ConfirmDialog *work);
void ConfirmDialog__Open(ConfirmDialog *work, ConfirmButtonsType type, BOOL useEngineB, u16 paletteRow, u8 oamPriority, u8 oamOrder, FontWindow *window, void *mpcFile, u16 msgSequence, s32 unused,
                         u16 frame);
void ConfirmDialog__SetPosition(ConfirmDialog *work, s16 x, s16 y);
void ConfirmDialog__Process(ConfirmDialog *work);
BOOL ConfirmDialog__IsOpen(ConfirmDialog *work);
BOOL ConfirmDialog__IsClosed(ConfirmDialog *work);
void ConfirmDialog__Close(ConfirmDialog *work);
ConfirmButtonsSelection ConfirmDialog__GetSelection(ConfirmDialog *work);

// its states
void ConfirmDialog__SetState(ConfirmDialog *work, ConfirmDialogState state);
void ConfirmDialog__State_StartOpening(ConfirmDialog *work);
void ConfirmDialog__State_Opening(ConfirmDialog *work);
void ConfirmDialog__State_Opened(ConfirmDialog *work);
void ConfirmDialog__State_WaitButtons(ConfirmDialog *work);
void ConfirmDialog__State_WaitClose(ConfirmDialog *work);
void ConfirmDialog__State_StartClosing(ConfirmDialog *work);
void ConfirmDialog__State_Closing(ConfirmDialog *work);
BOOL ConfirmDialog__IsAskedToClose(ConfirmDialog *work);
BOOL ConfirmDialog__HasButtons(ConfirmDialog *work);

#endif // RUSH_CONFIRMDIALOG_H
