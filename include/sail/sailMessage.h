#ifndef RUSH_SAILMESSAGE_H
#define RUSH_SAILMESSAGE_H

#include <stage/stageTask.h>
#include <game/text/fontWindow.h>
#include <game/text/fontWindowAnimator.h>
#include <game/text/fontAnimator.h>
#include <game/text/fontWindowMWControl.h>

// --------------------
// ENUMS
// --------------------

enum SailMessageFlags_
{
    SAILMESSAGE_FLAG_NONE           = 0,
    SAILMESSAGE_FLAG_TALKING        = 1 << 0,  // the window is open and the text is running: the portrait shows
    SAILMESSAGE_FLAG_CLOSING        = 1 << 1,  // the window closes: the portrait goes
    SAILMESSAGE_FLAG_CHILD_CHOSE    = 1 << 2,  // the options under it have been chosen
    SAILMESSAGE_FLAG_ADVANCE        = 1 << 3,  // go to the next page
    SAILMESSAGE_FLAG_SET_UP         = 1 << 4,  // it has a window to close with an animation
    SAILMESSAGE_FLAG_INSTANT_TEXT   = 1 << 5,  // the text is written at once
    SAILMESSAGE_FLAG_START_CLOSES   = 1 << 6,  // the START button (and B at a choice) closes it
    SAILMESSAGE_FLAG_SCROLL_OUT     = 1 << 7,  // after the last page the window slides off and the play goes on
    SAILMESSAGE_FLAG_ASK_CONTINUE   = 1 << 8,  // the question "continue?" appears under the text
    SAILMESSAGE_FLAG_AUTO_ADVANCE   = 1 << 9,  // the pages turn by themselves and the play isn't held
    SAILMESSAGE_FLAG_CONTINUE_DONE  = 1 << 10, // the question was answered with its second option
    SAILMESSAGE_FLAG_CONTINUE_SHOWN = 1 << 11, // the question was created
    SAILMESSAGE_FLAG_SECOND_HINT    = 1 << 12, // the text has another message to show before it slides off
    SAILMESSAGE_FLAG_TOUCHING       = 1 << 13, // the chosen option is held with the stylus
    SAILMESSAGE_FLAG_ANIM_STARTED   = 1 << 14, // the window's opening or closing has started
    SAILMESSAGE_FLAG_CLOSED         = 1 << 15, // the window finished closing
};

// --------------------
// STRUCTS
// --------------------

// The worker of a message or of the options under one
typedef struct SailMessage_
{
    FontWindow *fontWindow;
    FontWindowAnimator *window;
    FontWindowAnimator *window2; // the second screen's
    FontAnimator *animator;
    FontSpriteCopy *spriteCopy;  // the text copied to the second screen
    FontWindowMWControl *cursor; // only options have one
    StageTask *owner;
    StageTask *child;            // the options that answer it
    s32 selectDelay;             // frames from the choice to its effect
    u16 sequence;                // the message's number in its file
    u16 flags;                   // SailMessageFlags_
    u16 portraitAnim;
    s16 selection;
    s16 choiceMax; // the number of the last option
    s16 scrollY;
    void *tutorialFile;
} SailMessage;

// --------------------
// FUNCTIONS
// --------------------

StageTask *SailArriveMessage__Create(void);
StageTask *SailArriveMessageOptionFail__Create(void);
StageTask *SailPauseMessage__Create(void);
StageTask *SailTrainingDialog__Create(u16 id);
StageTask *SailTrainingContinueOption__Create(u32 option);
StageTask *SailTrainingFinishedDialog__Create(BOOL allClear);
s16 SailMessageCommon__GetSelection(StageTask *work);
StageTask *SailCharacterPortrait__Create(StageTask *parent);

#endif // !RUSH_SAILMESSAGE_H
