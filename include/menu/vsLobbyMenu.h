#ifndef RUSH_VSLOBBYMENU_H
#define RUSH_VSLOBBYMENU_H

#include <global.h>
#include <game/input/touchField.h>

#ifdef __cplusplus
extern "C"
{
#endif

// The lobby of a versus match (src/menu/vsLobbyMenu.c): the two players choose their characters and the host the
// stage. It is used by the local wireless versus and by the online one. What follows is what it lends to the screens
// it opens.

// --------------------
// STRUCTS
// --------------------

struct VSCharacterSelect_;

typedef struct VSLobbyMenuVars_
{
    void *state; // VSState
    struct VSCharacterSelect_ *characterSelect;
    void *lobbyMenu; // the lobby's work
} VSLobbyMenuVars;

typedef struct VSLobbySpriteInfo_
{
    u16 file; // member of the screen's files
    u16 anim;
    Vec2Fx16 pos;
    u8 paletteRow;
    u8 oamPriority;
    u8 oamOrder;
} VSLobbySpriteInfo;

// --------------------
// VARIABLES
// --------------------

extern VSLobbyMenuVars VSLobbyMenu__sVars;
extern const VSLobbySpriteInfo VSLobbyMenu__CharacterSelectSprites[]; // the sprites of the screen to choose the character

// --------------------
// FUNCTIONS
// --------------------

void VSLobbyMenu__Create(void);
void *VSLobbyMenu__GetSharedSprite(s32 id); // 0: the background of the windows, 1: the sprite of the host's choice
void VSLobbyMenu__ChooseCharacter(u32 character); // asks for a character
u32 VSLobbyMenu__GetCharacterAnswer(void);        // the answer: 0 none yet, 1 given, 2 taken by the other
u32 VSLobbyMenu__GetOpponentCharacter(void);      // what the other has: 0 nothing, 1 or 2
void VSLobbyMenu__SetStatus(u32 status, u32 value); // what the lobby shows and tells the other player
u32 VSLobbyMenu__GetChosenStage(void);            // the stage the host chose
u32 VSLobbyMenu__GetRandomStage(void);            // a stage at random
BOOL VSLobbyMenu__IsFirstMatch(void);             // not from the results: the stage's common files have to be loaded
u32 VSLobbyMenu__GetAllowedStages(void);          // the stages that can be chosen, a bit for each
TouchField *VSLobbyMenu__GetTouchField(void);
void VSLobbyMenu__SetFlag(u32 flag);
void VSLobbyMenu__RemoveFlag(u32 flag);
BOOL VSLobbyMenu__IsTimeUp(void); // the time to choose is over
void VSLobbyMenu__FadeSysTrack(s32 frames);
void VSLobbyMenu__ReleaseSysSound(void); // releases the menu's sounds

#ifdef __cplusplus
}
#endif

#endif // !RUSH_VSLOBBYMENU_H
