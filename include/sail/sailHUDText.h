#ifndef RUSH_SAILHUDTEXT_H
#define RUSH_SAILHUDTEXT_H

#include <stage/stageTask.h>

// --------------------
// FUNCTIONS
// --------------------

void SailHUDInitEvent__Create(void);
void SailClearedEvent__Create(void);
void SailRetireEvent__CreateFailText(void);
void SailRetireEvent__CreateFadeOut(void);

#endif // !RUSH_SAILHUDTEXT_H
