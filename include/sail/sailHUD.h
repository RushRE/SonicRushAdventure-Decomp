#ifndef RUSH_SAILHUD_H
#define RUSH_SAILHUD_H

#include <stage/stageTask.h>

// --------------------
// CONSTANTS
// --------------------

#define SAILHUD_ANIMATOR_COUNT 100 // animators of the HUD, and places for them
#define SAILHUD_NUDGE_COUNT    7

enum SailHUDFlags_
{
    SAILHUD_FLAG_INITIALIZED  = 1 << 0,  // the shown gauges were set from the player's
    SAILHUD_FLAG_SLIDE_IN     = 1 << 1,  // the pieces are still sliding in from the edges
    SAILHUD_FLAG_HIDDEN       = 1 << 2,
    SAILHUD_FLAG_HEALTH_LOW   = 1 << 3,  // tinted for health under a half
    SAILHUD_FLAG_HEALTH_ALERT = 1 << 4,  // blinking for health under a quarter
    SAILHUD_FLAG_NO_BOOST     = 1 << 5,
    SAILHUD_FLAG_NO_WEAPONS   = 1 << 6,
    SAILHUD_FLAG_NO_TIME      = 1 << 7,
    SAILHUD_FLAG_CHARGE_GAUGE = 1 << 8,  // the boost gauge shows the hover charge
    SAILHUD_FLAG_NO_COMBO     = 1 << 9,
    SAILHUD_FLAG_SONAR        = 1 << 10, // the submarine's screen
};

// --------------------
// STRUCTS
// --------------------

typedef struct SailScoreBonus_
{
    s16 posX;
    s16 posY;
    u16 lifeTimer;
    u16 offsetY;
    u16 num2;
    s32 num1;
} SailScoreBonus;

// the health bar over an enemy
typedef struct SailEnemyHealthBar_
{
    StageTask *target;
    u16 vanishTimer;
    s16 pips;          // health left, eight to a piece of the bar
    fx32 healthPerPip;
    fx32 offsetY;
    AnimatorSprite aniFull;
    AnimatorSprite aniEmpty;
    AnimatorSprite aniPartial;
    AnimatorSprite aniFrame;
} SailEnemyHealthBar;

// the gauges, numbers and weapons of the sailing
typedef struct SailHUD_
{
    u32 flags;
    u16 timer;
    s32 shownHealth;       // the gauge's value, moving towards the health
    s32 shownBoost;
    s32 health;            // copies of the player's, taken each frame
    s32 healthPrev;
    s32 boost;
    s32 healthMax;
    s32 healthHalf;
    s32 healthQuarter;
    s32 healthTrail;       // what the gauge blinks down from after a hit
    u16 healthCells;
    u16 boostCells;
    s16 trailDelay;
    s16 shakeTimer;
    u16 selectedWeapon;
    s32 weaponAmmo[3];
    u32 weaponCooldown[3];
    u32 weaponReadyTimer[3]; // flash after a cooldown ends
    s32 weaponSlide[3];      // the weapons not in use sit lower
    s16 cooldownBars[3];
    s16 torpedoBars;
    u16 ammoUseTimer;
    u16 sonarPingCount;
    u16 field_74;
    u16 field_76;
    u32 comboDigits;         // numbers as a digit a nibble, the leftmost lowest
    u32 comboDigitsPrev;
    s16 comboBounce[4];      // a digit each, and the last one the label's
    u32 scoreDigits;
    u32 scoreDigitsPrev;
    s32 time;
    AnimatorSprite animators[SAILHUD_ANIMATOR_COUNT];
    Vec2Fx32 nudge[SAILHUD_NUDGE_COUNT];           // shakes of the bullets and the used one
    Vec2Fx32 position[SAILHUD_ANIMATOR_COUNT];     // where each animator draws
    Vec2Fx32 introOffset[SAILHUD_ANIMATOR_COUNT];  // added while the HUD slides in or out
} SailHUD;

// --------------------
// VARIABLES
// --------------------

// file names of sailHUD.c that the assembly of the sailing's other files names too
extern char aSbJetLogoFixBa[];
extern char aSbFixTitleBac[];
extern char aSbLogoFixBac[];
extern char aSbFixClearBac[];
extern char aBbSbBb[];
extern char aSbArriveMsg[];
extern char aSbPauseMsg[];
extern char aNlTreBac[];
extern char aSbSilFixBac[];
extern char aSbFixBac[];
extern char aSbNumberBac[];
extern char aSbSilKeyBac[];
extern char aSbFixSubBpmBac[];

// --------------------
// FUNCTIONS
// --------------------

NOT_DECOMPILED StageTask *SailBoatWeaponIconHUD__Create(StageTask *parent, u16 anim, fx32 offsetX, fx32 offsetY);
NOT_DECOMPILED void SailBoatWeaponIconHUD__SetupObject(StageTask *work);
NOT_DECOMPILED void SailBoatWeaponIconHUD__State_WaitDialog(StageTask *work);
NOT_DECOMPILED StageTask *SailJetBoostHUD__Create(StageTask *parent, u16 anim, fx32 offsetX, fx32 offsetY);
NOT_DECOMPILED StageTask *SailHoverChargeHUD__Create(StageTask *parent, fx32 offsetX, fx32 offsetY);
NOT_DECOMPILED StageTask *SailSubReticleHUD__Create(StageTask *parent, u16 anim, fx32 offsetX, fx32 offsetY);
NOT_DECOMPILED SailHUD *SailHUD__Create(void);
NOT_DECOMPILED StageTask *SailEnemyHealthBar__Create(StageTask *parent);
NOT_DECOMPILED SailScoreBonus *SailScoreBonus__CreateWorld(VecFx32 *position, s32 score, s32 multiplier);
NOT_DECOMPILED SailScoreBonus *SailScoreBonus__CreateScreen(u16 x, u16 y, s32 score, s32 multiplier);

NOT_DECOMPILED void SailHUD__GetScore(u32 *value, u32 score, u32 max);
NOT_DECOMPILED void SailHUD__Func_2174A94(u32 a1, s16 a2, s16 a3, u16 a4, u16 a5);
NOT_DECOMPILED void SailHUD__Func_2174BA4(BOOL enabled);
NOT_DECOMPILED void SailHUD__Destructor(Task *task);
NOT_DECOMPILED void SailHUD__Main(void);
NOT_DECOMPILED void SailHUD__InitAnimator(SailHUD *work, s32 id, s32 animID, void *sprFile, u8 oamPriority, u8 oamUnknown, u16 flags, s32 a8, s32 a9);
NOT_DECOMPILED void SailHUD__InitCommonSprites(SailHUD *work);
NOT_DECOMPILED void SailHUD__InitBoatSprites(SailHUD *work);
NOT_DECOMPILED void SailHUD__InitSubmarineSprites(SailHUD *work);
NOT_DECOMPILED void SailHUD__UpdateValues(SailHUD *work);
NOT_DECOMPILED void SailHUD__UpdateAppearance(SailHUD *work);
NOT_DECOMPILED void SailHUD__UpdateGauges(SailHUD *work);
NOT_DECOMPILED void SailHUD__Draw(SailHUD *work);
NOT_DECOMPILED void SailHUD__DrawBoost(SailHUD *work);
NOT_DECOMPILED void SailHUD__DrawWeapons(SailHUD *work);
NOT_DECOMPILED void SailHUD__DrawSonar(SailHUD *work);
NOT_DECOMPILED void SailEnemyHealthBar__Destructor(Task *task);
NOT_DECOMPILED void SailEnemyHealthBar__Main(void);
NOT_DECOMPILED void SailScoreBonus__Main(void);
NOT_DECOMPILED void SailHUD__DrawNumbers(SailHUD *hud, u32 num1, u32 num2, u16 x, s16 y, u16 a6, u16 offsetY);
NOT_DECOMPILED void SailHUD__DrawResultNumber(SailHUD *a1, u32 a2, u16 a3, s16 a4, u16 a5);
NOT_DECOMPILED void SailHUD__DrawTime(SailHUD *a1, u32 a2, u16 a3, s16 a4, u16 a5, u16 a6, u16 a7, u16 a8, s32 a9);
NOT_DECOMPILED void SailHUD__DrawScore(SailHUD *a1, u16 a2, u16 a3, s32 a4);
NOT_DECOMPILED void SailHUD__DrawCombo(SailHUD *a1, u16 a2, u16 a3, s32 a4);

#endif // !RUSH_SAILHUD_H