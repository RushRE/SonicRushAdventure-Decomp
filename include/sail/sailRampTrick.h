#ifndef RUSH_SAILRAMPTRICK_H
#define RUSH_SAILRAMPTRICK_H

#include <game/system/task.h>
#include <game/graphics/sprite.h>

// --------------------
// CONSTANTS
// --------------------

#define SAILRAMPTRICK_ICON_COUNT    14
#define SAILRAMPTRICK_PATTERN_COUNT 30
#define SAILRAMPTRICK_STEP_COUNT    16

// --------------------
// ENUMS
// --------------------

enum SailRampTrickIconFlag_
{
    SAILRAMPTRICKICON_FLAG_ACTIVE    = 1 << 0,
    SAILRAMPTRICKICON_FLAG_OPEN      = 1 << 1, // shown, and can still be tapped
    SAILRAMPTRICKICON_FLAG_TAPPED    = 1 << 2,
    SAILRAMPTRICKICON_FLAG_WAITING   = 1 << 3, // its delay before it shows hasn't run out
    SAILRAMPTRICKICON_FLAG_IN_CHAIN  = 1 << 4, // after a chained step: its delay only runs once a trick was done
    SAILRAMPTRICKICON_FLAG_CHAIN     = 1 << 5, // closes by itself when its animation ends
};

enum SailRampTrickFlag_
{
    SAILRAMPTRICK_FLAG_RUNNING = 1 << 0, // icons of a jump are on the screen
    SAILRAMPTRICK_FLAG_SPAWN   = 1 << 1, // the pattern's icons are still to be made
    SAILRAMPTRICK_FLAG_WAIT    = 1 << 2, // no new pattern until the player lands
    SAILRAMPTRICK_FLAG_MISSED  = 1 << 3,
};

// --------------------
// STRUCTS
// --------------------

typedef struct SailRampTrickStep_
{
    u8 shape; // low 4 bits: the direction, in sixteenths of a turn; high 4: frames before it shows
    u8 x;
    u8 y;
    u8 flags; // SAILRAMPTRICKSTEP_*
} SailRampTrickStep;

typedef struct SailRampTrickIcon_
{
    s16 x;
    s16 y;
    s8 delay;
    s8 closeDelay;
    u8 direction;
    u8 flags;
    u8 trick; // the trick a tap on it does, 0 for none
    u8 padding;
    u8 anim;
    u8 order;
    AnimatorSprite3D animator;
} SailRampTrickIcon;

typedef struct SailRampTrick_
{
    SailRampTrickIcon icons[SAILRAMPTRICK_ICON_COUNT];
    u8 nextOrder; // the order of the icon to be tapped now
    u8 spawnCount;
    u16 flags;
    s16 missTimer;
    s16 trickCount;
    s16 offsetX;
} SailRampTrick;

// --------------------
// FUNCTIONS
// --------------------

void SailRampTrick__Create(void);

#endif // RUSH_SAILRAMPTRICK_H
