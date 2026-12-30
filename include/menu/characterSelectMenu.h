#ifndef RUSH_CHARACTERSELECTMENU_H
#define RUSH_CHARACTERSELECTMENU_H

#include <global.h>

#ifdef __cplusplus
extern "C"
{
#endif

// The screen to choose between Sonic and Blaze. The character goes to gameState.characterID[0].

// --------------------
// ENUMS
// --------------------

enum CharacterSelectMenuFlags_
{
    CHARACTERSELECTMENU_FLAG_NONE = 0,

    CHARACTERSELECTMENU_FLAG_FADE_IN                = 1 << 0,
    CHARACTERSELECTMENU_FLAG_FADE_ENGINE_A_ON_DECIDE = 1 << 1, // with both, or with the two of cancel, the music fades out too
    CHARACTERSELECTMENU_FLAG_FADE_ENGINE_B_ON_DECIDE = 1 << 2,
    CHARACTERSELECTMENU_FLAG_FADE_ENGINE_A_ON_CANCEL = 1 << 3,
    CHARACTERSELECTMENU_FLAG_FADE_ENGINE_B_ON_CANCEL = 1 << 4,
    CHARACTERSELECTMENU_FLAG_REVERSE_FADE_ON_DECIDE  = 1 << 5,
    CHARACTERSELECTMENU_FLAG_REVERSE_FADE_ON_CANCEL  = 1 << 6,
    CHARACTERSELECTMENU_FLAG_NO_CANCEL               = 1 << 7,
};
typedef u16 CharacterSelectMenuFlags;

enum CharacterSelectMenuSelection_
{
    CHARACTERSELECTMENU_SELECTION_NONE,
    CHARACTERSELECTMENU_SELECTION_DECIDED,
    CHARACTERSELECTMENU_SELECTION_CANCELLED,
};
typedef s32 CharacterSelectMenuSelection;

enum CharacterSelectMenuEvent_
{
    CHARACTERSELECTMENU_EVENT_DECIDED,
    CHARACTERSELECTMENU_EVENT_CANCELLED,
    CHARACTERSELECTMENU_EVENT_OPENED,
};
typedef s32 CharacterSelectMenuEvent;

// --------------------
// STRUCTS
// --------------------

typedef void (*CharacterSelectMenuCallback)(CharacterSelectMenuEvent event, s32 unused, void *context);

typedef struct CharacterSelectMenuAssets_
{
    void *archive; // the background, the portraits and their palettes
    void *sprBackButton;
    void *sprCursor;
    void *sprText;
    CharacterSelectMenuSelection selection; // set when the menu ends
    CharacterSelectMenuCallback callback;
    void *context;
} CharacterSelectMenuAssets;

// --------------------
// FUNCTIONS
// --------------------

CharacterSelectMenuAssets *CharacterSelectMenu__LoadAssets(void);
void CharacterSelectMenu__ReleaseAssets(CharacterSelectMenuAssets *assets);
void CharacterSelectMenu__Create(CharacterSelectMenuAssets *assets, BOOL useEngineB, CharacterSelectMenuFlags flags);
BOOL CharacterSelectMenu__IsFinished(CharacterSelectMenuAssets *assets);
CharacterSelectMenuSelection CharacterSelectMenu__GetSelection(CharacterSelectMenuAssets *assets);
void CharacterSelectMenu__SetCallback(CharacterSelectMenuAssets *assets, CharacterSelectMenuCallback callback, void *context);

#ifdef __cplusplus
}
#endif

#endif // RUSH_CHARACTERSELECTMENU_H
