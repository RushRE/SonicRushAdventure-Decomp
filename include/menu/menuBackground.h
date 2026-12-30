#ifndef RUSH_MENUBACKGROUND_H
#define RUSH_MENUBACKGROUND_H

#include <game/graphics/background.h>

#ifdef __cplusplus
extern "C"
{
#endif

// The pattern that moves behind the menus, on one screen or on both

// --------------------
// CONSTANTS
// --------------------

#define MENUBACKGROUND_NONE 0xFFFF // in place of a background's number: not on that screen

// --------------------
// ENUMS
// --------------------

enum MenuBackgroundID_
{
    MENUBACKGROUND_MENU,
    MENUBACKGROUND_TIME_ATTACK,

    MENUBACKGROUND_COUNT,
};
typedef u32 MenuBackgroundID;

enum MenuBackgroundFlags_
{
    MENUBACKGROUND_FLAG_LOADED = 1 << 0, // its colours and tiles were sent
};
typedef u32 MenuBackgroundFlags;

// --------------------
// STRUCTS
// --------------------

typedef struct MenuBackground_
{
    MenuBackgroundFlags flags;
    u16 bgID[2]; // for each screen, or MENUBACKGROUND_NONE
    fx32 x;
    fx32 y;
    Background background[2];
    void *mappings;
    void *file;
    BOOL moveInVBlank;
} MenuBackground;

// --------------------
// FUNCTIONS
// --------------------

void MenuBackground__LoadOne(MenuBackground *work, BOOL useEngineB, MenuBackgroundID id);
void MenuBackground__Load(MenuBackground *work, u16 bgA, u16 bgB, MenuBackgroundID id);
void MenuBackground__Restart(MenuBackground *work);
void MenuBackground__Process(MenuBackground *work);
void MenuBackground__SetMoveInVBlank(MenuBackground *work, BOOL enabled);
void MenuBackground__Release(MenuBackground *work);

#ifdef __cplusplus
}
#endif

#endif // RUSH_MENUBACKGROUND_H
