#include <game/graphics/renderCore.h>

// --------------------
// VARIABLES
// --------------------

const OSOwnerInfo gSystemOwnerInfo = { 0 };

// The original's are in asm/game/graphics/renderCore_vars.s, to have them in its order
#ifdef NON_MATCHING
const void *VRAMSystem__BGControllers[2][4] = { { (void *)REG_BG0CNT_ADDR, (void *)REG_BG1CNT_ADDR, (void *)REG_BG2CNT_ADDR, (void *)REG_BG3CNT_ADDR },
                                                { (void *)REG_DB_BG0CNT_ADDR, (void *)REG_DB_BG1CNT_ADDR, (void *)REG_DB_BG2CNT_ADDR, (void *)REG_DB_BG3CNT_ADDR } };

const void *VRAMSystem__VRAM_BG[2]  = { (void *)HW_BG_VRAM, (void *)HW_DB_BG_VRAM };
const void *VRAMSystem__VRAM_OBJ[2] = { (void *)HW_OBJ_VRAM, (void *)HW_DB_OBJ_VRAM };
#endif
