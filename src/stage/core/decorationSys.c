#include <stage/core/decorationSys.h>
#include <game/stage/eventManager.h>
#include <game/stage/gameSystem.h>
#include <game/game/gameState.h>
#include <game/object/objectManager.h>
#include <game/object/obj.h>

// Effects
#include <stage/effectTask.h>
#include <stage/effects/coralDebris.h>
#include <stage/effects/bridgeDebris.h>
#include <stage/effects/iceSparkles.h>
#include <stage/effects/waterBubble.h>
#include <stage/effects/waterWake.h>

// --------------------
// TYPES
// --------------------

typedef void (*DecorationSysInitFunc)(StageDecoration *work);

// --------------------
// ENUMS
// --------------------

enum DecorationFlags_
{
    DECOR_FLAG_NONE = 0x00,

    DECOR_FLAG_FLIP_X        = (1 << 0),
    DECOR_FLAG_FLIP_Y        = (1 << 1),
    DECOR_FLAG_4             = (1 << 2),
    DECOR_FLAG_LOW_PRIORITY  = (1 << 3),
    DECOR_FLAG_10            = (1 << 4),
    DECOR_FLAG_HIGH_PRIORITY = (1 << 5),
    DECOR_FLAG_40            = (1 << 6),
    DECOR_FLAG_PREPEND       = (1 << 7),
};
typedef u8 DecorationFlags;

enum DecorationDrawOrder_
{
    DECOR_DRAWORDER_25 = 0,
    DECOR_DRAWORDER_26 = 1,

    DECOR_DRAWORDER_NONE = 0xFF,
};
typedef s8 DecorationDrawOrder;

enum DecorationAssets
{
    DECOR_ASSET_Flipmush,
    DECOR_ASSET_Grass,
    DECOR_ASSET_Flw,
    DECOR_ASSET_Kinoko,
    DECOR_ASSET_Kinoko2,
    DECOR_ASSET_Palm,
    DECOR_ASSET_PipeFlw,
    DECOR_ASSET_Water,
    DECOR_ASSET_Suimen,
    DECOR_ASSET_BigLeaf,
    DECOR_ASSET_FlwTubo,
    DECOR_ASSET_Mo,
    DECOR_ASSET_GstTree,
    DECOR_ASSET_Cloud,
    DECOR_ASSET_SteamPipe,
    DECOR_ASSET_Decopipe,
    DECOR_ASSET_Chimney,
    DECOR_ASSET_Coral,
    DECOR_ASSET_Boat,
    DECOR_ASSET_Cannon,
    DECOR_ASSET_Mast,
    DECOR_ASSET_Rudder,
    DECOR_ASSET_Rope,
    DECOR_ASSET_AnchorRope3D,
    DECOR_ASSET_Barrel,
    DECOR_ASSET_Sail,
    DECOR_ASSET_Trampoline,
    DECOR_ASSET_Saku,
    DECOR_ASSET_Icicle,
    DECOR_ASSET_IceTree,
    DECOR_ASSET_Thunder,
    DECOR_ASSET_CloudSt6,
    DECOR_ASSET_Grass6,
    DECOR_ASSET_FallingWater,
    DECOR_ASSET_LeafWater,
    DECOR_ASSET_KojimaPalm,

    DECOR_ASSET_COUNT,
};

enum DecorationCommonType_
{
    DECOR_COMMONTYPE_STATIC,
    DECOR_COMMONTYPE_BREAKABLE,
    DECOR_COMMONTYPE_WHALE_POINT_CLOUD,
    DECOR_COMMONTYPE_GHOST_TREE_FACE,
    DECOR_COMMONTYPE_GHOST_TREE_EYE,
    DECOR_COMMONTYPE_SKY_BABYLON_FAR_CLOUD,
    DECOR_COMMONTYPE_SKY_BABYLON_NEAR_CLOUD,
    DECOR_COMMONTYPE_ICICLE,
    DECOR_COMMONTYPE_ICE_TREE,
    DECOR_COMMONTYPE_ANIMATED_INSTANCE,
    DECOR_COMMONTYPE_ANIMATED_GLOBAL,

    DECOR_COMMONTYPE_COUNT,
};
typedef u8 DecorationCommonType;

// --------------------
// STRUCTS
// --------------------

struct DecorAnimatorSlot
{
    StageDecoration *childAnimator;
    s16 childCount;
    u16 childType;
};

struct DecorAsset
{
    const char *path;
    u16 fileID;
};

struct DecorConfig
{
    u8 assetID;
    DecorationFlags flags;
    u8 animID;
    u8 palAnimID;
    u8 palAnimFlags;
    DecorationDrawOrder oamOrder;
    u8 spriteID;
    DecorationCommonType type;
};

struct DecorRect
{
    s8 left;
    s8 top;
    s8 right;
    s8 bottom;
};

// --------------------
// VARIABLES
// --------------------

static DecorationSys *sDecorationSysWorkSingleton;

static u32 sTempDecorBitfield[(1 + DECORATIONSYS_TEMPLIST_SIZE + (32 - 1)) / 32];
static struct DecorAnimatorSlot sDecorAnimatorList[4];
static MapDecor sTempDecorList[DECORATIONSYS_TEMPLIST_SIZE];
static OBS_DATA_WORK sDecorFileList[20];
static OBS_SPRITE_REF sDecorSpriteRefList[55];

#ifndef NON_MATCHING
NOT_DECOMPILED void *DecorationSys__rangeTable;
NOT_DECOMPILED void *DecorationSys__offsetTable;
NOT_DECOMPILED struct DecorRect DecorationSys__rectList[DECOR_COMMONTYPE_COUNT];
NOT_DECOMPILED DecorationSysInitFunc DecorationSys__initTable[DECOR_COMMONTYPE_COUNT];
NOT_DECOMPILED u8 _021876CC[8];
NOT_DECOMPILED const struct DecorConfig decorInfo3D[];

NOT_DECOMPILED const struct DecorAsset decorAssets[DECOR_ASSET_COUNT];
#else
// One entry for each of the two whales
static const s16 DecorationSys__rangeTable[2]  = { 50, 64 };         // half width of its cloud of points
static const s16 DecorationSys__offsetTable[2] = { -0x400, -0x500 }; // how far the cloud sits from its place

static const struct DecorRect DecorationSys__rectList[DECOR_COMMONTYPE_COUNT] = {
    [DECOR_COMMONTYPE_STATIC]                 = { -48, -32, 0, 0 },
    [DECOR_COMMONTYPE_BREAKABLE]              = { -20, -20, 20, 0 },
    [DECOR_COMMONTYPE_WHALE_POINT_CLOUD]      = { 0, -16, 16, 16 },
    [DECOR_COMMONTYPE_GHOST_TREE_FACE]        = { -16, -16, 16, 0 },
    [DECOR_COMMONTYPE_GHOST_TREE_EYE]         = { 16, -48, 48, 0 },
    [DECOR_COMMONTYPE_SKY_BABYLON_FAR_CLOUD]  = { 4, -32, 32, -8 },
    [DECOR_COMMONTYPE_SKY_BABYLON_NEAR_CLOUD] = { 8, 0, 48, 48 },
    [DECOR_COMMONTYPE_ICICLE]                 = { 8, 8, 26, 32 },
    [DECOR_COMMONTYPE_ICE_TREE]               = { 0, -32, 16, 0 },
    [DECOR_COMMONTYPE_ANIMATED_INSTANCE]      = { 0, -48, 32, 0 },
    [DECOR_COMMONTYPE_ANIMATED_GLOBAL]        = { 0, -32, 32, 0 },
};

static const DecorationSysInitFunc DecorationSys__initTable[DECOR_COMMONTYPE_COUNT] = {
    [DECOR_COMMONTYPE_STATIC]                 = NULL,
    [DECOR_COMMONTYPE_BREAKABLE]              = DecorationSys__InitCmn_Breakable,
    [DECOR_COMMONTYPE_WHALE_POINT_CLOUD]      = DecorationSys__InitCmn_WhalePointCloud,
    [DECOR_COMMONTYPE_GHOST_TREE_FACE]        = DecorationSys__InitCmn_GhostTreeFace,
    [DECOR_COMMONTYPE_GHOST_TREE_EYE]         = DecorationSys__InitCmn_GhostTreeEye,
    [DECOR_COMMONTYPE_SKY_BABYLON_FAR_CLOUD]  = DecorationSys__InitCmn_SkyBabylonFarCloud,
    [DECOR_COMMONTYPE_SKY_BABYLON_NEAR_CLOUD] = DecorationSys__InitCmn_SkyBabylonNearCloud,
    [DECOR_COMMONTYPE_ICICLE]                 = DecorationSys__InitCmn_Icicle,
    [DECOR_COMMONTYPE_ICE_TREE]               = DecorationSys__InitCmn_IceTree,
    [DECOR_COMMONTYPE_ANIMATED_INSTANCE]      = DecorationSys__InitCmn_AnimatedInstance,
    [DECOR_COMMONTYPE_ANIMATED_GLOBAL]        = DecorationSys__InitCmn_AnimatedGlobal,
};

static const u8 _021876CC[8] = { 0, 1, 2, 0, 1, 2, 0, 1 };

static const struct DecorConfig decorInfo3D[] = {
    { .assetID      = DECOR_ASSET_AnchorRope3D,
      .flags        = DECOR_FLAG_NONE,
      .animID       = 3,
      .palAnimID    = 3,
      .palAnimFlags = 0x48,
      .oamOrder     = DECOR_DRAWORDER_25,
      .spriteID     = 9,
      .type         = DECOR_COMMONTYPE_STATIC },

    { .assetID      = DECOR_ASSET_AnchorRope3D,
      .flags        = DECOR_FLAG_NONE,
      .animID       = 4,
      .palAnimID    = 4,
      .palAnimFlags = 0x48,
      .oamOrder     = DECOR_DRAWORDER_25,
      .spriteID     = 10,
      .type         = DECOR_COMMONTYPE_STATIC },

    { .assetID      = DECOR_ASSET_AnchorRope3D,
      .flags        = DECOR_FLAG_NONE,
      .animID       = 5,
      .palAnimID    = 5,
      .palAnimFlags = 0x48,
      .oamOrder     = DECOR_DRAWORDER_25,
      .spriteID     = 11,
      .type         = DECOR_COMMONTYPE_STATIC },
};

static const struct DecorAsset decorAssets[DECOR_ASSET_COUNT] = {
    [DECOR_ASSET_Flipmush]     = { .path = "/act/ac_gmk_flipmush.bac", .fileID = 0 },
    [DECOR_ASSET_Grass]        = { .path = "/act/ac_dec_grass.bac", .fileID = 1 },
    [DECOR_ASSET_Flw]          = { .path = "/act/ac_dec_flw.bac", .fileID = 2 },
    [DECOR_ASSET_Kinoko]       = { .path = "/act/ac_dec_kinoko.bac", .fileID = 3 },
    [DECOR_ASSET_Kinoko2]      = { .path = "/act/ac_dec_kinoko2.bac", .fileID = 4 },
    [DECOR_ASSET_Palm]         = { .path = "/act/ac_dec_palm.bac", .fileID = 5 },
    [DECOR_ASSET_PipeFlw]      = { .path = "/act/ac_dec_pipe_flw.bac", .fileID = 6 },
    [DECOR_ASSET_Water]        = { .path = "/act/ac_eff_water.bac", .fileID = 7 },
    [DECOR_ASSET_Suimen]       = { .path = "/act/ac_dec_suimen.bac", .fileID = 8 },
    [DECOR_ASSET_BigLeaf]      = { .path = "/act/ac_dec_big_leaf.bac", .fileID = 9 },
    [DECOR_ASSET_FlwTubo]      = { .path = "/act/ac_dec_flw_tubo.bac", .fileID = 10 },
    [DECOR_ASSET_Mo]           = { .path = "/act/ac_dec_mo.bac", .fileID = 11 },
    [DECOR_ASSET_GstTree]      = { .path = "/act/ac_dec_gst_tree.bac", .fileID = 12 },
    [DECOR_ASSET_Cloud]        = { .path = "/act/ac_dec_cloud.bac", .fileID = 13 },
    [DECOR_ASSET_SteamPipe]    = { .path = "/act/ac_dec_pipe_steam.bac", .fileID = 0 },
    [DECOR_ASSET_Decopipe]     = { .path = "/act/ac_dec_decopipe.bac", .fileID = 1 },
    [DECOR_ASSET_Chimney]      = { .path = "/act/ac_dec_chimney.bac", .fileID = 2 },
    [DECOR_ASSET_Coral]        = { .path = "/act/ac_dec_coral.bac", .fileID = 0 },
    [DECOR_ASSET_Boat]         = { .path = "/act/ac_dec_boat.bac", .fileID = 0 },
    [DECOR_ASSET_Cannon]       = { .path = "/act/ac_dec_cannon.bac", .fileID = 1 },
    [DECOR_ASSET_Mast]         = { .path = "/act/ac_dec_mast.bac", .fileID = 2 },
    [DECOR_ASSET_Rudder]       = { .path = "/act/ac_dec_rudder.bac", .fileID = 3 },
    [DECOR_ASSET_Rope]         = { .path = "/act/ac_dec_rope.bac", .fileID = 4 },
    [DECOR_ASSET_AnchorRope3D] = { .path = "/act/ac_dec_anchor_rope3d.bac", .fileID = 5 },
    [DECOR_ASSET_Barrel]       = { .path = "/act/ac_gmk_barrel.bac", .fileID = 6 },
    [DECOR_ASSET_Sail]         = { .path = "/act/ac_dec_sail.bac", .fileID = 7 },
    [DECOR_ASSET_Trampoline]   = { .path = "/act/ac_dec_trampoline.bac", .fileID = 8 },
    [DECOR_ASSET_Saku]         = { .path = "/act/ac_dec_saku.bac", .fileID = 9 },
    [DECOR_ASSET_Icicle]       = { .path = "/act/ac_dec_icicle.bac", .fileID = 0 },
    [DECOR_ASSET_IceTree]      = { .path = "/act/ac_dec_ice_tree.bac", .fileID = 1 },
    [DECOR_ASSET_Thunder]      = { .path = "/act/ac_dec_thunder.bac", .fileID = 0 },
    [DECOR_ASSET_CloudSt6]     = { .path = "/act/ac_dec_cloud_st6.bac", .fileID = 1 },
    [DECOR_ASSET_Grass6]       = { .path = "/act/ac_dec_grass6.bac", .fileID = 2 },
    [DECOR_ASSET_FallingWater] = { .path = "/act/ac_dec_falling_water.bac", .fileID = 0 },
    [DECOR_ASSET_LeafWater]    = { .path = "/act/ac_dec_leaf_water.bac", .fileID = 1 },
    [DECOR_ASSET_KojimaPalm]   = { .path = "/act/ac_dec_kojima_palm.bac", .fileID = 0 },
};

#endif

static const struct DecorConfig sDecorInfo[MAPDECOR_COUNT] = {
    [MAPDECOR_0] = { .assetID      = DECOR_ASSET_Flipmush,
                     .flags        = DECOR_FLAG_NONE,
                     .animID       = 1,
                     .palAnimID    = 1,
                     .palAnimFlags = 0x80,
                     .oamOrder     = DECOR_DRAWORDER_25,
                     .spriteID     = 0,
                     .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_1] = { .assetID      = DECOR_ASSET_Flipmush,
                     .flags        = DECOR_FLAG_NONE,
                     .animID       = 1,
                     .palAnimID    = 1,
                     .palAnimFlags = 0x80,
                     .oamOrder     = DECOR_DRAWORDER_25,
                     .spriteID     = 0,
                     .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_2] = { .assetID      = DECOR_ASSET_Flipmush,
                     .flags        = DECOR_FLAG_NONE,
                     .animID       = 1,
                     .palAnimID    = 1,
                     .palAnimFlags = 0x80,
                     .oamOrder     = DECOR_DRAWORDER_25,
                     .spriteID     = 0,
                     .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_3] = { .assetID      = DECOR_ASSET_Flipmush,
                     .flags        = DECOR_FLAG_NONE,
                     .animID       = 1,
                     .palAnimID    = 1,
                     .palAnimFlags = 0x80,
                     .oamOrder     = DECOR_DRAWORDER_25,
                     .spriteID     = 0,
                     .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_4] = { .assetID      = DECOR_ASSET_Flipmush,
                     .flags        = DECOR_FLAG_NONE,
                     .animID       = 1,
                     .palAnimID    = 1,
                     .palAnimFlags = 0x80,
                     .oamOrder     = DECOR_DRAWORDER_25,
                     .spriteID     = 0,
                     .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_5] = { .assetID      = DECOR_ASSET_Flipmush,
                     .flags        = DECOR_FLAG_NONE,
                     .animID       = 1,
                     .palAnimID    = 1,
                     .palAnimFlags = 0x80,
                     .oamOrder     = DECOR_DRAWORDER_25,
                     .spriteID     = 0,
                     .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_6] = { .assetID      = DECOR_ASSET_Flipmush,
                     .flags        = DECOR_FLAG_NONE,
                     .animID       = 1,
                     .palAnimID    = 1,
                     .palAnimFlags = 0x80,
                     .oamOrder     = DECOR_DRAWORDER_25,
                     .spriteID     = 0,
                     .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_7] = { .assetID      = DECOR_ASSET_Flipmush,
                     .flags        = DECOR_FLAG_NONE,
                     .animID       = 1,
                     .palAnimID    = 1,
                     .palAnimFlags = 0x80,
                     .oamOrder     = DECOR_DRAWORDER_25,
                     .spriteID     = 0,
                     .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_8] = { .assetID      = DECOR_ASSET_Flipmush,
                     .flags        = DECOR_FLAG_NONE,
                     .animID       = 1,
                     .palAnimID    = 1,
                     .palAnimFlags = 0x80,
                     .oamOrder     = DECOR_DRAWORDER_25,
                     .spriteID     = 0,
                     .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_9] = { .assetID      = DECOR_ASSET_Flipmush,
                     .flags        = DECOR_FLAG_NONE,
                     .animID       = 1,
                     .palAnimID    = 1,
                     .palAnimFlags = 0x80,
                     .oamOrder     = DECOR_DRAWORDER_25,
                     .spriteID     = 0,
                     .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_10] = { .assetID      = DECOR_ASSET_Flipmush,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 1,
                      .palAnimID    = 1,
                      .palAnimFlags = 0x80,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_11] = { .assetID      = DECOR_ASSET_Flipmush,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 1,
                      .palAnimID    = 1,
                      .palAnimFlags = 0x80,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_12] = { .assetID      = DECOR_ASSET_Flipmush,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 1,
                      .palAnimID    = 1,
                      .palAnimFlags = 0x80,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_13] = { .assetID      = DECOR_ASSET_Flipmush,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 1,
                      .palAnimID    = 1,
                      .palAnimFlags = 0x80,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_14] = { .assetID      = DECOR_ASSET_Flipmush,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 1,
                      .palAnimID    = 1,
                      .palAnimFlags = 0x80,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_15] = { .assetID      = DECOR_ASSET_Flipmush,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 1,
                      .palAnimID    = 1,
                      .palAnimFlags = 0x80,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_16] = { .assetID      = DECOR_ASSET_Flipmush,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 1,
                      .palAnimID    = 1,
                      .palAnimFlags = 0x0E,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_17] = { .assetID      = DECOR_ASSET_Flipmush,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 2,
                      .palAnimID    = 2,
                      .palAnimFlags = 0x0E,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 1,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_18] = { .assetID      = DECOR_ASSET_Flipmush,
                      .flags        = DECOR_FLAG_FLIP_X,
                      .animID       = 2,
                      .palAnimID    = 2,
                      .palAnimFlags = 0x0E,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 1,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_19] = { .assetID      = DECOR_ASSET_Grass,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 2,
                      .palAnimID    = 2,
                      .palAnimFlags = 0x0F,
                      .oamOrder     = DECOR_DRAWORDER_NONE,
                      .spriteID     = 2,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_20] = { .assetID      = DECOR_ASSET_Grass,
                      .flags        = DECOR_FLAG_FLIP_X,
                      .animID       = 2,
                      .palAnimID    = 2,
                      .palAnimFlags = 0x0F,
                      .oamOrder     = DECOR_DRAWORDER_NONE,
                      .spriteID     = 2,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_21] = { .assetID      = DECOR_ASSET_Grass,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 3,
                      .palAnimID    = 3,
                      .palAnimFlags = 0x0F,
                      .oamOrder     = DECOR_DRAWORDER_NONE,
                      .spriteID     = 3,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_22] = { .assetID      = DECOR_ASSET_Grass,
                      .flags        = DECOR_FLAG_FLIP_X,
                      .animID       = 3,
                      .palAnimID    = 3,
                      .palAnimFlags = 0x0F,
                      .oamOrder     = DECOR_DRAWORDER_NONE,
                      .spriteID     = 3,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_23] = { .assetID      = DECOR_ASSET_Grass,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 4,
                      .palAnimID    = 4,
                      .palAnimFlags = 0x0F,
                      .oamOrder     = DECOR_DRAWORDER_NONE,
                      .spriteID     = 4,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_24] = { .assetID      = DECOR_ASSET_Grass,
                      .flags        = DECOR_FLAG_FLIP_X,
                      .animID       = 4,
                      .palAnimID    = 4,
                      .palAnimFlags = 0x0F,
                      .oamOrder     = DECOR_DRAWORDER_NONE,
                      .spriteID     = 4,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_25] = { .assetID      = DECOR_ASSET_Grass,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 0,
                      .palAnimID    = 0,
                      .palAnimFlags = 0x0F,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 5,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_26] = { .assetID      = DECOR_ASSET_Grass,
                      .flags        = DECOR_FLAG_FLIP_X,
                      .animID       = 0,
                      .palAnimID    = 0,
                      .palAnimFlags = 0x0F,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 5,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_27] = { .assetID      = DECOR_ASSET_Grass,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 1,
                      .palAnimID    = 1,
                      .palAnimFlags = 0x0F,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 6,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_28] = { .assetID      = DECOR_ASSET_Grass,
                      .flags        = DECOR_FLAG_FLIP_X,
                      .animID       = 1,
                      .palAnimID    = 1,
                      .palAnimFlags = 0x0F,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 6,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_29] = { .assetID      = DECOR_ASSET_Flw,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 0,
                      .palAnimID    = 0,
                      .palAnimFlags = 0x10,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 7,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_30] = { .assetID      = DECOR_ASSET_Flw,
                      .flags        = DECOR_FLAG_FLIP_X,
                      .animID       = 0,
                      .palAnimID    = 0,
                      .palAnimFlags = 0x10,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 7,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_31] = { .assetID      = DECOR_ASSET_Kinoko2,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 0,
                      .palAnimID    = 0,
                      .palAnimFlags = 0x12,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 8,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_32] = { .assetID      = DECOR_ASSET_Kinoko2,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 1,
                      .palAnimID    = 1,
                      .palAnimFlags = 0x12,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 9,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_33] = { .assetID      = DECOR_ASSET_Kinoko2,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 2,
                      .palAnimID    = 2,
                      .palAnimFlags = 0x12,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0xA,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_34] = { .assetID      = DECOR_ASSET_Kinoko,
                      .flags        = DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 0,
                      .palAnimID    = 0,
                      .palAnimFlags = 0x11,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0xB,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_35] = { .assetID      = DECOR_ASSET_Kinoko,
                      .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 0,
                      .palAnimID    = 0,
                      .palAnimFlags = 0x11,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0xB,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_36] = { .assetID      = DECOR_ASSET_Kinoko,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 1,
                      .palAnimID    = 1,
                      .palAnimFlags = 0x11,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0xC,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_37] = { .assetID      = DECOR_ASSET_Kinoko,
                      .flags        = DECOR_FLAG_FLIP_X,
                      .animID       = 1,
                      .palAnimID    = 1,
                      .palAnimFlags = 0x11,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0xC,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_38] = { .assetID      = DECOR_ASSET_Kinoko,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 2,
                      .palAnimID    = 2,
                      .palAnimFlags = 0x11,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0xD,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_39] = { .assetID      = DECOR_ASSET_Kinoko,
                      .flags        = DECOR_FLAG_FLIP_X,
                      .animID       = 2,
                      .palAnimID    = 2,
                      .palAnimFlags = 0x11,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0xD,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_40] = { .assetID      = DECOR_ASSET_Kinoko,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 3,
                      .palAnimID    = 3,
                      .palAnimFlags = 0x11,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0xE,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_41] = { .assetID      = DECOR_ASSET_Kinoko,
                      .flags        = DECOR_FLAG_FLIP_X,
                      .animID       = 3,
                      .palAnimID    = 3,
                      .palAnimFlags = 0x11,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0xE,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_42] = { .assetID      = DECOR_ASSET_Kinoko,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 4,
                      .palAnimID    = 4,
                      .palAnimFlags = 0x11,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0xF,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_43] = { .assetID      = DECOR_ASSET_Kinoko,
                      .flags        = DECOR_FLAG_FLIP_X,
                      .animID       = 4,
                      .palAnimID    = 4,
                      .palAnimFlags = 0x11,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0xF,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_44] = { .assetID      = DECOR_ASSET_Kinoko,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 5,
                      .palAnimID    = 5,
                      .palAnimFlags = 0x11,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x10,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_45] = { .assetID      = DECOR_ASSET_Kinoko,
                      .flags        = DECOR_FLAG_FLIP_X,
                      .animID       = 5,
                      .palAnimID    = 5,
                      .palAnimFlags = 0x11,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x10,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_46] = { .assetID      = DECOR_ASSET_Palm,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 0,
                      .palAnimID    = 0,
                      .palAnimFlags = 0x13,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x11,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_47] = { .assetID      = DECOR_ASSET_Palm,
                      .flags        = DECOR_FLAG_FLIP_X,
                      .animID       = 0,
                      .palAnimID    = 0,
                      .palAnimFlags = 0x13,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x11,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_48] = { .assetID      = DECOR_ASSET_PipeFlw,
                      .flags        = DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 0,
                      .palAnimID    = 0,
                      .palAnimFlags = 0x09,
                      .oamOrder     = DECOR_DRAWORDER_26,
                      .spriteID     = 0x12,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_49] = { .assetID      = DECOR_ASSET_PipeFlw,
                      .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 0,
                      .palAnimID    = 0,
                      .palAnimFlags = 0x09,
                      .oamOrder     = DECOR_DRAWORDER_26,
                      .spriteID     = 0x12,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_50] = { .assetID      = DECOR_ASSET_PipeFlw,
                      .flags        = DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 1,
                      .palAnimID    = 1,
                      .palAnimFlags = 0x09,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x13,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_51] = { .assetID      = DECOR_ASSET_PipeFlw,
                      .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 1,
                      .palAnimID    = 1,
                      .palAnimFlags = 0x09,
                      .oamOrder     = DECOR_DRAWORDER_26,
                      .spriteID     = 0x13,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_52] = { .assetID      = DECOR_ASSET_PipeFlw,
                      .flags        = DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 2,
                      .palAnimID    = 2,
                      .palAnimFlags = 0x09,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x14,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_53] = { .assetID      = DECOR_ASSET_PipeFlw,
                      .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 2,
                      .palAnimID    = 2,
                      .palAnimFlags = 0x09,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x14,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_54] = { .assetID      = DECOR_ASSET_PipeFlw,
                      .flags        = DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 3,
                      .palAnimID    = 3,
                      .palAnimFlags = 0x09,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x15,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_55] = { .assetID      = DECOR_ASSET_PipeFlw,
                      .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 3,
                      .palAnimID    = 3,
                      .palAnimFlags = 0x09,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x15,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_56] = { .assetID      = DECOR_ASSET_PipeFlw,
                      .flags        = DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 4,
                      .palAnimID    = 4,
                      .palAnimFlags = 0x09,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x16,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_57] = { .assetID      = DECOR_ASSET_PipeFlw,
                      .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 4,
                      .palAnimID    = 4,
                      .palAnimFlags = 0x09,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x16,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_58] = { .assetID      = DECOR_ASSET_PipeFlw,
                      .flags        = DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 5,
                      .palAnimID    = 5,
                      .palAnimFlags = 0x09,
                      .oamOrder     = DECOR_DRAWORDER_NONE,
                      .spriteID     = 0x17,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_59] = { .assetID      = DECOR_ASSET_PipeFlw,
                      .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 5,
                      .palAnimID    = 5,
                      .palAnimFlags = 0x09,
                      .oamOrder     = DECOR_DRAWORDER_NONE,
                      .spriteID     = 0x17,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_60] = { .assetID      = DECOR_ASSET_Grass,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 5,
                      .palAnimID    = 5,
                      .palAnimFlags = 0x0F,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x18,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_61] = { .assetID      = DECOR_ASSET_Grass,
                      .flags        = DECOR_FLAG_FLIP_X,
                      .animID       = 5,
                      .palAnimID    = 5,
                      .palAnimFlags = 0x0F,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x18,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_62] = { .assetID      = DECOR_ASSET_Grass,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 6,
                      .palAnimID    = 6,
                      .palAnimFlags = 0x0F,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x19,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_63] = { .assetID      = DECOR_ASSET_Grass,
                      .flags        = DECOR_FLAG_FLIP_X,
                      .animID       = 6,
                      .palAnimID    = 6,
                      .palAnimFlags = 0x0F,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x19,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_64] = { .assetID      = DECOR_ASSET_Water,
                      .flags        = DECOR_FLAG_40,
                      .animID       = 3,
                      .palAnimID    = 3,
                      .palAnimFlags = 0x21,
                      .oamOrder     = DECOR_DRAWORDER_NONE,
                      .spriteID     = 0x1A,
                      .type         = DECOR_COMMONTYPE_ANIMATED_GLOBAL },

    [MAPDECOR_65] = { .assetID      = DECOR_ASSET_Suimen,
                      .flags        = DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 0,
                      .palAnimID    = 0,
                      .palAnimFlags = 0x16,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x1B,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_66] = { .assetID      = DECOR_ASSET_BigLeaf,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 0,
                      .palAnimID    = 0,
                      .palAnimFlags = 0x18,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x1C,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_67] = { .assetID      = DECOR_ASSET_BigLeaf,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 1,
                      .palAnimID    = 1,
                      .palAnimFlags = 0x18,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x1D,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_68] = { .assetID      = DECOR_ASSET_BigLeaf,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 2,
                      .palAnimID    = 2,
                      .palAnimFlags = 0x18,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x1E,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_69] = { .assetID      = DECOR_ASSET_BigLeaf,
                      .flags        = DECOR_FLAG_FLIP_X,
                      .animID       = 2,
                      .palAnimID    = 2,
                      .palAnimFlags = 0x18,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x1E,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_70] = { .assetID      = DECOR_ASSET_BigLeaf,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 3,
                      .palAnimID    = 3,
                      .palAnimFlags = 0x18,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x1F,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_71] = { .assetID      = DECOR_ASSET_BigLeaf,
                      .flags        = DECOR_FLAG_FLIP_X,
                      .animID       = 3,
                      .palAnimID    = 3,
                      .palAnimFlags = 0x18,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x1F,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_72] = { .assetID      = DECOR_ASSET_BigLeaf,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 4,
                      .palAnimID    = 4,
                      .palAnimFlags = 0x18,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x20,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_73] = { .assetID      = DECOR_ASSET_BigLeaf,
                      .flags        = DECOR_FLAG_FLIP_X,
                      .animID       = 4,
                      .palAnimID    = 4,
                      .palAnimFlags = 0x18,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x20,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_74] = { .assetID      = DECOR_ASSET_BigLeaf,
                      .flags        = DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 5,
                      .palAnimID    = 5,
                      .palAnimFlags = 0x18,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x21,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_75] = { .assetID      = DECOR_ASSET_BigLeaf,
                      .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 5,
                      .palAnimID    = 5,
                      .palAnimFlags = 0x18,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x21,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_76] = { .assetID      = DECOR_ASSET_BigLeaf,
                      .flags        = DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 6,
                      .palAnimID    = 6,
                      .palAnimFlags = 0x18,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x22,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_77] = { .assetID      = DECOR_ASSET_BigLeaf,
                      .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 6,
                      .palAnimID    = 6,
                      .palAnimFlags = 0x18,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x22,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_78] = { .assetID      = DECOR_ASSET_Palm,
                      .flags        = DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 1,
                      .palAnimID    = 1,
                      .palAnimFlags = 0x13,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x23,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_79] = { .assetID      = DECOR_ASSET_Palm,
                      .flags        = DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 2,
                      .palAnimID    = 2,
                      .palAnimFlags = 0x13,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x24,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_80] = { .assetID      = DECOR_ASSET_Palm,
                      .flags        = DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 3,
                      .palAnimID    = 3,
                      .palAnimFlags = 0x13,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x25,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_81] = { .assetID      = DECOR_ASSET_Palm,
                      .flags        = DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 4,
                      .palAnimID    = 4,
                      .palAnimFlags = 0x13,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x26,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_82] = { .assetID      = DECOR_ASSET_Flw,
                      .flags        = DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 1,
                      .palAnimID    = 1,
                      .palAnimFlags = 0x10,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x27,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_83] = { .assetID      = DECOR_ASSET_Flw,
                      .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 1,
                      .palAnimID    = 1,
                      .palAnimFlags = 0x10,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x27,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_84] = { .assetID      = DECOR_ASSET_Kinoko,
                      .flags        = DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 0,
                      .palAnimID    = 6,
                      .palAnimFlags = 0x19,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0xB,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_85] = { .assetID      = DECOR_ASSET_Kinoko,
                      .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 0,
                      .palAnimID    = 6,
                      .palAnimFlags = 0x19,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0xB,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_86] = { .assetID      = DECOR_ASSET_Kinoko,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 2,
                      .palAnimID    = 6,
                      .palAnimFlags = 0x19,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0xD,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_87] = { .assetID      = DECOR_ASSET_Kinoko,
                      .flags        = DECOR_FLAG_FLIP_X,
                      .animID       = 2,
                      .palAnimID    = 6,
                      .palAnimFlags = 0x19,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0xD,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_88] = { .assetID      = DECOR_ASSET_Kinoko,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 4,
                      .palAnimID    = 6,
                      .palAnimFlags = 0x19,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0xF,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_89] = { .assetID      = DECOR_ASSET_Kinoko,
                      .flags        = DECOR_FLAG_FLIP_X,
                      .animID       = 4,
                      .palAnimID    = 6,
                      .palAnimFlags = 0x19,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0xF,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_90] = { .assetID      = DECOR_ASSET_Kinoko,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 5,
                      .palAnimID    = 6,
                      .palAnimFlags = 0x19,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x10,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_91] = { .assetID      = DECOR_ASSET_Kinoko,
                      .flags        = DECOR_FLAG_FLIP_X,
                      .animID       = 5,
                      .palAnimID    = 6,
                      .palAnimFlags = 0x19,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x10,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_92] = { .assetID      = DECOR_ASSET_Kinoko2,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 0,
                      .palAnimID    = 3,
                      .palAnimFlags = 0x1A,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 8,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_93] = { .assetID      = DECOR_ASSET_Kinoko2,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 1,
                      .palAnimID    = 3,
                      .palAnimFlags = 0x1A,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 9,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_94] = { .assetID      = DECOR_ASSET_Kinoko2,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 2,
                      .palAnimID    = 3,
                      .palAnimFlags = 0x1A,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0xA,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_95] = { .assetID      = DECOR_ASSET_Kinoko2,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 0,
                      .palAnimID    = 4,
                      .palAnimFlags = 0x1B,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 8,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_96] = { .assetID      = DECOR_ASSET_Kinoko2,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 1,
                      .palAnimID    = 4,
                      .palAnimFlags = 0x1B,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 9,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_97] = { .assetID      = DECOR_ASSET_Kinoko2,
                      .flags        = DECOR_FLAG_NONE,
                      .animID       = 2,
                      .palAnimID    = 4,
                      .palAnimFlags = 0x1B,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0xA,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_98] = { .assetID      = DECOR_ASSET_FlwTubo,
                      .flags        = DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 0,
                      .palAnimID    = 0,
                      .palAnimFlags = 0x1C,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x28,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_99] = { .assetID      = DECOR_ASSET_FlwTubo,
                      .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                      .animID       = 0,
                      .palAnimID    = 0,
                      .palAnimFlags = 0x1C,
                      .oamOrder     = DECOR_DRAWORDER_25,
                      .spriteID     = 0x28,
                      .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_100] = { .assetID      = DECOR_ASSET_FlwTubo,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x1C,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x29,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_101] = { .assetID      = DECOR_ASSET_FlwTubo,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 2,
                       .palAnimID    = 2,
                       .palAnimFlags = 0x1C,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x2A,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_102] = { .assetID      = DECOR_ASSET_Flipmush,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 1,
                       .palAnimID    = 4,
                       .palAnimFlags = 0x1D,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_103] = { .assetID      = DECOR_ASSET_Flipmush,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 2,
                       .palAnimID    = 4,
                       .palAnimFlags = 0x1D,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 1,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_104] = { .assetID      = DECOR_ASSET_Flipmush,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 2,
                       .palAnimID    = 4,
                       .palAnimFlags = 0x1D,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 1,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_105] = { .assetID      = DECOR_ASSET_Mo,
                       .flags        = DECOR_FLAG_4 | DECOR_FLAG_10,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x0A,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x2B,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_106] = { .assetID      = DECOR_ASSET_Mo,
                       .flags        = DECOR_FLAG_4 | DECOR_FLAG_10,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x0A,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x2C,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_107] = { .assetID      = DECOR_ASSET_Mo,
                       .flags        = DECOR_FLAG_4 | DECOR_FLAG_10,
                       .animID       = 2,
                       .palAnimID    = 2,
                       .palAnimFlags = 0x0A,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x2D,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_108] = { .assetID      = DECOR_ASSET_Mo,
                       .flags        = DECOR_FLAG_4 | DECOR_FLAG_LOW_PRIORITY | DECOR_FLAG_10,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x0A,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x2B,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_109] = { .assetID      = DECOR_ASSET_Mo,
                       .flags        = DECOR_FLAG_4 | DECOR_FLAG_LOW_PRIORITY | DECOR_FLAG_10,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x0A,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x2C,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_110] = { .assetID      = DECOR_ASSET_Mo,
                       .flags        = DECOR_FLAG_4 | DECOR_FLAG_LOW_PRIORITY | DECOR_FLAG_10,
                       .animID       = 2,
                       .palAnimID    = 2,
                       .palAnimFlags = 0x0A,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x2D,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_111] = { .assetID      = DECOR_ASSET_Flipmush,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x00,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_112] = { .assetID      = DECOR_ASSET_SteamPipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x26,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_113] = { .assetID      = DECOR_ASSET_SteamPipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x26,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 1,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_114] = { .assetID      = DECOR_ASSET_SteamPipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 2,
                       .palAnimID    = 2,
                       .palAnimFlags = 0x26,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 2,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_115] = { .assetID      = DECOR_ASSET_SteamPipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 3,
                       .palAnimID    = 3,
                       .palAnimFlags = 0x26,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 3,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_116] = { .assetID      = DECOR_ASSET_SteamPipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 4,
                       .palAnimID    = 4,
                       .palAnimFlags = 0x26,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 4,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_117] = { .assetID      = DECOR_ASSET_SteamPipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 5,
                       .palAnimID    = 5,
                       .palAnimFlags = 0x26,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 5,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_118] = { .assetID      = DECOR_ASSET_SteamPipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 6,
                       .palAnimID    = 6,
                       .palAnimFlags = 0x26,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 6,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_119] = { .assetID      = DECOR_ASSET_SteamPipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 7,
                       .palAnimID    = 7,
                       .palAnimFlags = 0x26,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 7,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_120] = { .assetID      = DECOR_ASSET_SteamPipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 8,
                       .palAnimID    = 8,
                       .palAnimFlags = 0x26,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 8,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_121] = { .assetID      = DECOR_ASSET_SteamPipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 9,
                       .palAnimID    = 9,
                       .palAnimFlags = 0x26,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 9,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_122] = { .assetID      = DECOR_ASSET_SteamPipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 10,
                       .palAnimID    = 10,
                       .palAnimFlags = 0x26,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xA,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_123] = { .assetID      = DECOR_ASSET_SteamPipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 11,
                       .palAnimID    = 11,
                       .palAnimFlags = 0x26,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xB,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_124] = { .assetID      = DECOR_ASSET_SteamPipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 12,
                       .palAnimID    = 12,
                       .palAnimFlags = 0x26,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xC,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_125] = { .assetID      = DECOR_ASSET_SteamPipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 13,
                       .palAnimID    = 13,
                       .palAnimFlags = 0x26,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xD,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_126] = { .assetID      = DECOR_ASSET_SteamPipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 14,
                       .palAnimID    = 14,
                       .palAnimFlags = 0x26,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xE,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_127] = { .assetID      = DECOR_ASSET_SteamPipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 15,
                       .palAnimID    = 15,
                       .palAnimFlags = 0x26,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xF,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_128] = { .assetID      = DECOR_ASSET_GstTree,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x27,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x2E,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_129] = { .assetID      = DECOR_ASSET_GstTree,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x27,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x2E,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_130] = { .assetID      = DECOR_ASSET_GstTree,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x27,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x2F,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_131] = { .assetID      = DECOR_ASSET_GstTree,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x27,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x2F,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_132] = { .assetID      = DECOR_ASSET_GstTree,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 2,
                       .palAnimID    = 2,
                       .palAnimFlags = 0x27,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x30,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_133] = { .assetID      = DECOR_ASSET_GstTree,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 2,
                       .palAnimID    = 2,
                       .palAnimFlags = 0x27,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x30,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_134] = { .assetID      = DECOR_ASSET_GstTree,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 3,
                       .palAnimID    = 3,
                       .palAnimFlags = 0x27,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x31,
                       .type         = DECOR_COMMONTYPE_GHOST_TREE_FACE },

    [MAPDECOR_135] = { .assetID      = DECOR_ASSET_GstTree,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 3,
                       .palAnimID    = 3,
                       .palAnimFlags = 0x27,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x31,
                       .type         = DECOR_COMMONTYPE_GHOST_TREE_FACE },

    [MAPDECOR_136] = { .assetID      = DECOR_ASSET_GstTree,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 4,
                       .palAnimID    = 4,
                       .palAnimFlags = 0x27,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x32,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_137] = { .assetID      = DECOR_ASSET_GstTree,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 4,
                       .palAnimID    = 4,
                       .palAnimFlags = 0x27,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x32,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_138] = { .assetID      = DECOR_ASSET_Decopipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x2E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x10,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_139] = { .assetID      = DECOR_ASSET_Decopipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x2E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x11,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_140] = { .assetID      = DECOR_ASSET_Decopipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 2,
                       .palAnimID    = 2,
                       .palAnimFlags = 0x2E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x12,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_141] = { .assetID      = DECOR_ASSET_Decopipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 3,
                       .palAnimID    = 3,
                       .palAnimFlags = 0x2E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x13,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_142] = { .assetID      = DECOR_ASSET_Decopipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 4,
                       .palAnimID    = 4,
                       .palAnimFlags = 0x2E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x14,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_143] = { .assetID      = DECOR_ASSET_Decopipe,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 4,
                       .palAnimID    = 4,
                       .palAnimFlags = 0x2E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x14,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_144] = { .assetID      = DECOR_ASSET_Decopipe,
                       .flags        = DECOR_FLAG_FLIP_Y | DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 4,
                       .palAnimID    = 4,
                       .palAnimFlags = 0x2E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x14,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_145] = { .assetID      = DECOR_ASSET_Decopipe,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_FLIP_Y | DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 4,
                       .palAnimID    = 4,
                       .palAnimFlags = 0x2E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x14,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_146] = { .assetID      = DECOR_ASSET_Decopipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 5,
                       .palAnimID    = 5,
                       .palAnimFlags = 0x2E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x15,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_147] = { .assetID      = DECOR_ASSET_Decopipe,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 5,
                       .palAnimID    = 5,
                       .palAnimFlags = 0x2E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x15,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_148] = { .assetID      = DECOR_ASSET_Decopipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 6,
                       .palAnimID    = 6,
                       .palAnimFlags = 0x2E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x16,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_149] = { .assetID      = DECOR_ASSET_Decopipe,
                       .flags        = DECOR_FLAG_FLIP_Y | DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 6,
                       .palAnimID    = 6,
                       .palAnimFlags = 0x2E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x16,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_150] = { .assetID      = DECOR_ASSET_Decopipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 7,
                       .palAnimID    = 7,
                       .palAnimFlags = 0x2E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x17,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_151] = { .assetID      = DECOR_ASSET_Decopipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 8,
                       .palAnimID    = 8,
                       .palAnimFlags = 0x2E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x18,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_152] = { .assetID      = DECOR_ASSET_Decopipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 11,
                       .palAnimID    = 11,
                       .palAnimFlags = 0x2E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x19,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_153] = { .assetID      = DECOR_ASSET_Decopipe,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 11,
                       .palAnimID    = 11,
                       .palAnimFlags = 0x2E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x19,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_154] = { .assetID      = DECOR_ASSET_Decopipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 12,
                       .palAnimID    = 12,
                       .palAnimFlags = 0x2E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x1A,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_155] = { .assetID      = DECOR_ASSET_Decopipe,
                       .flags        = DECOR_FLAG_FLIP_Y | DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 12,
                       .palAnimID    = 12,
                       .palAnimFlags = 0x2E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x1A,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_156] = { .assetID      = DECOR_ASSET_Decopipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 9,
                       .palAnimID    = 9,
                       .palAnimFlags = 0x2E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x1B,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_157] = { .assetID      = DECOR_ASSET_Decopipe,
                       .flags        = DECOR_FLAG_FLIP_Y | DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 9,
                       .palAnimID    = 9,
                       .palAnimFlags = 0x2E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x1B,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_158] = { .assetID      = DECOR_ASSET_Decopipe,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 10,
                       .palAnimID    = 10,
                       .palAnimFlags = 0x2E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x1C,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_159] = { .assetID      = DECOR_ASSET_Decopipe,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 10,
                       .palAnimID    = 10,
                       .palAnimFlags = 0x2E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x1C,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_160] = { .assetID      = DECOR_ASSET_Chimney,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x2F,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x1D,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_161] = { .assetID      = DECOR_ASSET_Chimney,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x2F,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x1E,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_162] = { .assetID      = DECOR_ASSET_Chimney,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 2,
                       .palAnimID    = 2,
                       .palAnimFlags = 0x2F,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x1F,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_163] = { .assetID      = DECOR_ASSET_Chimney,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 2,
                       .palAnimID    = 2,
                       .palAnimFlags = 0x2F,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x1F,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_164] = { .assetID      = DECOR_ASSET_Chimney,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 3,
                       .palAnimID    = 3,
                       .palAnimFlags = 0x2F,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x20,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_165] = { .assetID      = DECOR_ASSET_Chimney,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 3,
                       .palAnimID    = 3,
                       .palAnimFlags = 0x2F,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x20,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_166] = { .assetID      = DECOR_ASSET_Chimney,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 4,
                       .palAnimID    = 4,
                       .palAnimFlags = 0x2F,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x21,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_167] = { .assetID      = DECOR_ASSET_Chimney,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 4,
                       .palAnimID    = 4,
                       .palAnimFlags = 0x2F,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x21,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_168] = { .assetID      = DECOR_ASSET_Chimney,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 5,
                       .palAnimID    = 5,
                       .palAnimFlags = 0x2F,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x22,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_169] = { .assetID      = DECOR_ASSET_Chimney,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 6,
                       .palAnimID    = 6,
                       .palAnimFlags = 0x2F,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x23,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_170] = { .assetID      = DECOR_ASSET_Chimney,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 7,
                       .palAnimID    = 7,
                       .palAnimFlags = 0x2F,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x24,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_171] = { .assetID      = DECOR_ASSET_Icicle,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x3D,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0,
                       .type         = DECOR_COMMONTYPE_ICICLE },

    [MAPDECOR_172] = { .assetID      = DECOR_ASSET_Icicle,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x3D,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0,
                       .type         = DECOR_COMMONTYPE_ICICLE },

    [MAPDECOR_173] = { .assetID      = DECOR_ASSET_Icicle,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x3D,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0,
                       .type         = DECOR_COMMONTYPE_ICICLE },

    [MAPDECOR_174] = { .assetID      = DECOR_ASSET_Icicle,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x3D,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0,
                       .type         = DECOR_COMMONTYPE_ICICLE },

    [MAPDECOR_175] = { .assetID      = DECOR_ASSET_Icicle,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x3D,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 1,
                       .type         = DECOR_COMMONTYPE_ICICLE },

    [MAPDECOR_176] = { .assetID      = DECOR_ASSET_Icicle,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 2,
                       .palAnimID    = 2,
                       .palAnimFlags = 0x3D,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 2,
                       .type         = DECOR_COMMONTYPE_ICICLE },

    [MAPDECOR_177] = { .assetID      = DECOR_ASSET_IceTree,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x3F,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 3,
                       .type         = DECOR_COMMONTYPE_ICE_TREE },

    [MAPDECOR_178] = { .assetID      = DECOR_ASSET_IceTree,
                       .flags        = DECOR_FLAG_HIGH_PRIORITY,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x3F,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 3,
                       .type         = DECOR_COMMONTYPE_ICE_TREE },

    [MAPDECOR_179] = { .assetID      = DECOR_ASSET_IceTree,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x3E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 4,
                       .type         = DECOR_COMMONTYPE_ICE_TREE },

    [MAPDECOR_180] = { .assetID      = DECOR_ASSET_IceTree,
                       .flags        = DECOR_FLAG_HIGH_PRIORITY,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x3E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 4,
                       .type         = DECOR_COMMONTYPE_ICE_TREE },

    [MAPDECOR_181] = { .assetID      = DECOR_ASSET_IceTree,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 2,
                       .palAnimID    = 2,
                       .palAnimFlags = 0x40,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 5,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_182] = { .assetID      = DECOR_ASSET_IceTree,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 2,
                       .palAnimID    = 2,
                       .palAnimFlags = 0x40,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 5,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_183] = { .assetID      = DECOR_ASSET_IceTree,
                       .flags        = DECOR_FLAG_HIGH_PRIORITY,
                       .animID       = 2,
                       .palAnimID    = 2,
                       .palAnimFlags = 0x40,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 5,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_184] = { .assetID      = DECOR_ASSET_IceTree,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_HIGH_PRIORITY,
                       .animID       = 2,
                       .palAnimID    = 2,
                       .palAnimFlags = 0x40,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 5,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_185] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x41,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_186] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x41,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 1,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_187] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 2,
                       .palAnimID    = 2,
                       .palAnimFlags = 0x42,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 2,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_188] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 2,
                       .palAnimID    = 2,
                       .palAnimFlags = 0x42,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 2,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_189] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 3,
                       .palAnimID    = 3,
                       .palAnimFlags = 0x42,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 3,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_190] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 3,
                       .palAnimID    = 3,
                       .palAnimFlags = 0x42,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 3,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_191] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 4,
                       .palAnimID    = 4,
                       .palAnimFlags = 0x42,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 4,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_192] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 4,
                       .palAnimID    = 4,
                       .palAnimFlags = 0x42,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 4,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_193] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 5,
                       .palAnimID    = 5,
                       .palAnimFlags = 0x42,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 5,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_194] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 5,
                       .palAnimID    = 5,
                       .palAnimFlags = 0x42,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 5,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_195] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 2,
                       .palAnimID    = 6,
                       .palAnimFlags = 0x43,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 2,
                       .type         = DECOR_COMMONTYPE_BREAKABLE },

    [MAPDECOR_196] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 2,
                       .palAnimID    = 6,
                       .palAnimFlags = 0x43,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 2,
                       .type         = DECOR_COMMONTYPE_BREAKABLE },

    [MAPDECOR_197] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 3,
                       .palAnimID    = 6,
                       .palAnimFlags = 0x43,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 3,
                       .type         = DECOR_COMMONTYPE_BREAKABLE },

    [MAPDECOR_198] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 3,
                       .palAnimID    = 6,
                       .palAnimFlags = 0x43,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 3,
                       .type         = DECOR_COMMONTYPE_BREAKABLE },

    [MAPDECOR_199] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 4,
                       .palAnimID    = 6,
                       .palAnimFlags = 0x43,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 4,
                       .type         = DECOR_COMMONTYPE_BREAKABLE },

    [MAPDECOR_200] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 4,
                       .palAnimID    = 6,
                       .palAnimFlags = 0x43,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 4,
                       .type         = DECOR_COMMONTYPE_BREAKABLE },

    [MAPDECOR_201] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 5,
                       .palAnimID    = 6,
                       .palAnimFlags = 0x43,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 5,
                       .type         = DECOR_COMMONTYPE_BREAKABLE },

    [MAPDECOR_202] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 5,
                       .palAnimID    = 6,
                       .palAnimFlags = 0x43,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 5,
                       .type         = DECOR_COMMONTYPE_BREAKABLE },

    [MAPDECOR_203] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_4,
                       .animID       = 7,
                       .palAnimID    = 7,
                       .palAnimFlags = 0x44,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 6,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_204] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_4,
                       .animID       = 7,
                       .palAnimID    = 7,
                       .palAnimFlags = 0x44,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 6,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_205] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_4,
                       .animID       = 8,
                       .palAnimID    = 8,
                       .palAnimFlags = 0x44,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 7,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_206] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_4,
                       .animID       = 8,
                       .palAnimID    = 8,
                       .palAnimFlags = 0x44,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 7,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_207] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 9,
                       .palAnimID    = 9,
                       .palAnimFlags = 0x45,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 8,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_208] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 9,
                       .palAnimID    = 9,
                       .palAnimFlags = 0x45,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 8,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_209] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 10,
                       .palAnimID    = 10,
                       .palAnimFlags = 0x45,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 9,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_210] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 10,
                       .palAnimID    = 10,
                       .palAnimFlags = 0x45,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 9,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_211] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 11,
                       .palAnimID    = 11,
                       .palAnimFlags = 0x45,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xA,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_212] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 11,
                       .palAnimID    = 11,
                       .palAnimFlags = 0x45,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xA,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_213] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 12,
                       .palAnimID    = 12,
                       .palAnimFlags = 0x42,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xB,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_214] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 12,
                       .palAnimID    = 12,
                       .palAnimFlags = 0x42,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xB,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_215] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 13,
                       .palAnimID    = 13,
                       .palAnimFlags = 0x42,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xC,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_216] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 13,
                       .palAnimID    = 13,
                       .palAnimFlags = 0x42,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xC,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_217] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 12,
                       .palAnimID    = 6,
                       .palAnimFlags = 0x43,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xB,
                       .type         = DECOR_COMMONTYPE_BREAKABLE },

    [MAPDECOR_218] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 12,
                       .palAnimID    = 6,
                       .palAnimFlags = 0x43,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xB,
                       .type         = DECOR_COMMONTYPE_BREAKABLE },

    [MAPDECOR_219] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 13,
                       .palAnimID    = 6,
                       .palAnimFlags = 0x43,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xC,
                       .type         = DECOR_COMMONTYPE_BREAKABLE },

    [MAPDECOR_220] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 13,
                       .palAnimID    = 6,
                       .palAnimFlags = 0x43,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xC,
                       .type         = DECOR_COMMONTYPE_BREAKABLE },

    [MAPDECOR_221] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 14,
                       .palAnimID    = 14,
                       .palAnimFlags = 0x42,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xD,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_222] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 14,
                       .palAnimID    = 14,
                       .palAnimFlags = 0x42,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xD,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_223] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 15,
                       .palAnimID    = 15,
                       .palAnimFlags = 0x42,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xE,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_224] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 15,
                       .palAnimID    = 15,
                       .palAnimFlags = 0x42,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xE,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_225] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 14,
                       .palAnimID    = 6,
                       .palAnimFlags = 0x43,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xD,
                       .type         = DECOR_COMMONTYPE_BREAKABLE },

    [MAPDECOR_226] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 14,
                       .palAnimID    = 6,
                       .palAnimFlags = 0x43,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xD,
                       .type         = DECOR_COMMONTYPE_BREAKABLE },

    [MAPDECOR_227] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 15,
                       .palAnimID    = 6,
                       .palAnimFlags = 0x43,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xE,
                       .type         = DECOR_COMMONTYPE_BREAKABLE },

    [MAPDECOR_228] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 15,
                       .palAnimID    = 6,
                       .palAnimFlags = 0x43,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xE,
                       .type         = DECOR_COMMONTYPE_BREAKABLE },

    [MAPDECOR_229] = { .assetID      = DECOR_ASSET_Boat,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x46,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_230] = { .assetID      = DECOR_ASSET_Cannon,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x47,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 1,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_231] = { .assetID      = DECOR_ASSET_Mast,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x48,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 2,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_232] = { .assetID      = DECOR_ASSET_Mast,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x48,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 2,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_233] = { .assetID      = DECOR_ASSET_Mast,
                       .flags        = DECOR_FLAG_FLIP_Y,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x48,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 2,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_234] = { .assetID      = DECOR_ASSET_Mast,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_FLIP_Y,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x48,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 2,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_235] = { .assetID      = DECOR_ASSET_Mast,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x48,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 3,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_236] = { .assetID      = DECOR_ASSET_Mast,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x48,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 3,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_237] = { .assetID      = DECOR_ASSET_Mast,
                       .flags        = DECOR_FLAG_FLIP_Y,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x48,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 3,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_238] = { .assetID      = DECOR_ASSET_Mast,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_FLIP_Y,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x48,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 3,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_239] = { .assetID      = DECOR_ASSET_Rudder,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x49,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 4,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_240] = { .assetID      = DECOR_ASSET_Rope,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x48,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 5,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_241] = { .assetID      = DECOR_ASSET_AnchorRope3D,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x00,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 6,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_242] = { .assetID      = DECOR_ASSET_AnchorRope3D,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 1,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x01,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 7,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_243] = { .assetID      = DECOR_ASSET_AnchorRope3D,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 2,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x02,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 8,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_244] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_4,
                       .animID       = 16,
                       .palAnimID    = 16,
                       .palAnimFlags = 0x42,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 3,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_245] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_4,
                       .animID       = 16,
                       .palAnimID    = 16,
                       .palAnimFlags = 0x42,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 3,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_246] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_4,
                       .animID       = 17,
                       .palAnimID    = 17,
                       .palAnimFlags = 0x42,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 4,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_247] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_4,
                       .animID       = 17,
                       .palAnimID    = 17,
                       .palAnimFlags = 0x42,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 4,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_248] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_4,
                       .animID       = 18,
                       .palAnimID    = 18,
                       .palAnimFlags = 0x42,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 5,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_249] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_4,
                       .animID       = 18,
                       .palAnimID    = 18,
                       .palAnimFlags = 0x42,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 5,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_250] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_4,
                       .animID       = 19,
                       .palAnimID    = 19,
                       .palAnimFlags = 0x42,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xB,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_251] = { .assetID      = DECOR_ASSET_Coral,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_4,
                       .animID       = 19,
                       .palAnimID    = 19,
                       .palAnimFlags = 0x42,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xB,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_252] = { .assetID      = DECOR_ASSET_Barrel,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 5,
                       .palAnimID    = 5,
                       .palAnimFlags = 0x5E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xC,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_253] = { .assetID      = DECOR_ASSET_Barrel,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 4,
                       .palAnimID    = 4,
                       .palAnimFlags = 0x54,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xD,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_254] = { .assetID      = DECOR_ASSET_Sail,
                       .flags        = DECOR_FLAG_40,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x58,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xE,
                       .type         = DECOR_COMMONTYPE_ANIMATED_GLOBAL },

    [MAPDECOR_255] = { .assetID      = DECOR_ASSET_Trampoline,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x59,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xF,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_256] = { .assetID      = DECOR_ASSET_Trampoline,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x59,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xF,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_257] = { .assetID      = DECOR_ASSET_Trampoline,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x59,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x10,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_258] = { .assetID      = DECOR_ASSET_Trampoline,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x59,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x10,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_259] = { .assetID      = DECOR_ASSET_Trampoline,
                       .flags        = DECOR_FLAG_FLIP_Y,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x59,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x10,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_260] = { .assetID      = DECOR_ASSET_Trampoline,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_FLIP_Y,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x59,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x10,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_261] = { .assetID      = DECOR_ASSET_Cloud,
                       .flags        = DECOR_FLAG_HIGH_PRIORITY,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x60,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x33,
                       .type         = DECOR_COMMONTYPE_WHALE_POINT_CLOUD },

    [MAPDECOR_262] = { .assetID      = DECOR_ASSET_Cloud,
                       .flags        = DECOR_FLAG_HIGH_PRIORITY,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x60,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x34,
                       .type         = DECOR_COMMONTYPE_WHALE_POINT_CLOUD },

    [MAPDECOR_263] = { .assetID      = DECOR_ASSET_SteamPipe,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x26,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_264] = { .assetID      = DECOR_ASSET_SteamPipe,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x26,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 1,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_265] = { .assetID      = DECOR_ASSET_SteamPipe,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 2,
                       .palAnimID    = 2,
                       .palAnimFlags = 0x26,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 2,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_266] = { .assetID      = DECOR_ASSET_SteamPipe,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 3,
                       .palAnimID    = 3,
                       .palAnimFlags = 0x26,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 3,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_267] = { .assetID      = DECOR_ASSET_SteamPipe,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 4,
                       .palAnimID    = 4,
                       .palAnimFlags = 0x26,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 4,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_268] = { .assetID      = DECOR_ASSET_SteamPipe,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 5,
                       .palAnimID    = 5,
                       .palAnimFlags = 0x26,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 5,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_269] = { .assetID      = DECOR_ASSET_SteamPipe,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 6,
                       .palAnimID    = 6,
                       .palAnimFlags = 0x26,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 6,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_270] = { .assetID      = DECOR_ASSET_SteamPipe,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 7,
                       .palAnimID    = 7,
                       .palAnimFlags = 0x26,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 7,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_271] = { .assetID      = DECOR_ASSET_Thunder,
                       .flags        = DECOR_FLAG_40,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x66,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0,
                       .type         = DECOR_COMMONTYPE_ANIMATED_GLOBAL },

    [MAPDECOR_272] = { .assetID      = DECOR_ASSET_CloudSt6,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x06,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 1,
                       .type         = DECOR_COMMONTYPE_SKY_BABYLON_FAR_CLOUD },

    [MAPDECOR_273] = { .assetID      = DECOR_ASSET_CloudSt6,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x06,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 2,
                       .type         = DECOR_COMMONTYPE_SKY_BABYLON_FAR_CLOUD },

    [MAPDECOR_274] = { .assetID      = DECOR_ASSET_CloudSt6,
                       .flags        = DECOR_FLAG_HIGH_PRIORITY,
                       .animID       = 2,
                       .palAnimID    = 2,
                       .palAnimFlags = 0x06,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 3,
                       .type         = DECOR_COMMONTYPE_SKY_BABYLON_NEAR_CLOUD },

    [MAPDECOR_275] = { .assetID      = DECOR_ASSET_CloudSt6,
                       .flags        = DECOR_FLAG_HIGH_PRIORITY,
                       .animID       = 3,
                       .palAnimID    = 3,
                       .palAnimFlags = 0x06,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 4,
                       .type         = DECOR_COMMONTYPE_SKY_BABYLON_NEAR_CLOUD },

    [MAPDECOR_276] = { .assetID      = DECOR_ASSET_Flipmush,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x00,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_277] = { .assetID      = DECOR_ASSET_FallingWater,
                       .flags        = DECOR_FLAG_40,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x5D,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0,
                       .type         = DECOR_COMMONTYPE_ANIMATED_GLOBAL },

    [MAPDECOR_278] = { .assetID      = DECOR_ASSET_FallingWater,
                       .flags        = DECOR_FLAG_40,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x5D,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 1,
                       .type         = DECOR_COMMONTYPE_ANIMATED_GLOBAL },

    [MAPDECOR_279] = { .assetID      = DECOR_ASSET_FallingWater,
                       .flags        = DECOR_FLAG_40,
                       .animID       = 2,
                       .palAnimID    = 2,
                       .palAnimFlags = 0x5D,
                       .oamOrder     = DECOR_DRAWORDER_NONE,
                       .spriteID     = 2,
                       .type         = DECOR_COMMONTYPE_ANIMATED_GLOBAL },

    [MAPDECOR_280] = { .assetID      = DECOR_ASSET_LeafWater,
                       .flags        = DECOR_FLAG_40,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x5F,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 3,
                       .type         = DECOR_COMMONTYPE_ANIMATED_GLOBAL },

    [MAPDECOR_281] = { .assetID      = DECOR_ASSET_Flipmush,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x00,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_282] = { .assetID      = DECOR_ASSET_Flipmush,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x00,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_283] = { .assetID      = DECOR_ASSET_Grass6,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x68,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 5,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_284] = { .assetID      = DECOR_ASSET_Grass6,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x68,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 6,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_285] = { .assetID      = DECOR_ASSET_Grass6,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 2,
                       .palAnimID    = 2,
                       .palAnimFlags = 0x68,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 7,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_286] = { .assetID      = DECOR_ASSET_Grass6,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 2,
                       .palAnimID    = 2,
                       .palAnimFlags = 0x68,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 7,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_287] = { .assetID      = DECOR_ASSET_Grass6,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 3,
                       .palAnimID    = 3,
                       .palAnimFlags = 0x68,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 8,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_288] = { .assetID      = DECOR_ASSET_Grass6,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 4,
                       .palAnimID    = 4,
                       .palAnimFlags = 0x68,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 9,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_289] = { .assetID      = DECOR_ASSET_Barrel,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 7,
                       .palAnimID    = 7,
                       .palAnimFlags = 0x54,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x11,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_290] = { .assetID      = DECOR_ASSET_Saku,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x59,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x12,
                       .type         = DECOR_COMMONTYPE_BREAKABLE },

    [MAPDECOR_291] = { .assetID      = DECOR_ASSET_Saku,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x59,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x12,
                       .type         = DECOR_COMMONTYPE_BREAKABLE },

    [MAPDECOR_292] = { .assetID      = DECOR_ASSET_Saku,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x59,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x13,
                       .type         = DECOR_COMMONTYPE_BREAKABLE },

    [MAPDECOR_293] = { .assetID      = DECOR_ASSET_Saku,
                       .flags        = DECOR_FLAG_FLIP_X | DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x59,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x13,
                       .type         = DECOR_COMMONTYPE_BREAKABLE },

    [MAPDECOR_294] = { .assetID      = DECOR_ASSET_Saku,
                       .flags        = DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 2,
                       .palAnimID    = 2,
                       .palAnimFlags = 0x59,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0x14,
                       .type         = DECOR_COMMONTYPE_BREAKABLE },

    [MAPDECOR_295] = { .assetID      = DECOR_ASSET_KojimaPalm,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x6E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_296] = { .assetID      = DECOR_ASSET_KojimaPalm,
                       .flags        = DECOR_FLAG_FLIP_X,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x6E,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0,
                       .type         = DECOR_COMMONTYPE_STATIC },

    [MAPDECOR_297] = { .assetID      = DECOR_ASSET_GstTree,
                       .flags        = DECOR_FLAG_NONE,
                       .animID       = 5,
                       .palAnimID    = 5,
                       .palAnimFlags = 0x27,
                       .oamOrder     = DECOR_DRAWORDER_26,
                       .spriteID     = 0x35,
                       .type         = DECOR_COMMONTYPE_GHOST_TREE_EYE },

    [MAPDECOR_298] = { .assetID      = DECOR_ASSET_Thunder,
                       .flags        = DECOR_FLAG_4 | DECOR_FLAG_PREPEND,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x66,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0,
                       .type         = DECOR_COMMONTYPE_ANIMATED_INSTANCE },

    [MAPDECOR_299] = { .assetID      = DECOR_ASSET_Sail,
                       .flags        = DECOR_FLAG_4 | DECOR_FLAG_PREPEND,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x58,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0xE,
                       .type         = DECOR_COMMONTYPE_ANIMATED_INSTANCE },

    [MAPDECOR_300] = { .assetID      = DECOR_ASSET_Water,
                       .flags        = DECOR_FLAG_4 | DECOR_FLAG_LOW_PRIORITY,
                       .animID       = 3,
                       .palAnimID    = 3,
                       .palAnimFlags = 0x21,
                       .oamOrder     = DECOR_DRAWORDER_NONE,
                       .spriteID     = 0x1A,
                       .type         = DECOR_COMMONTYPE_ANIMATED_INSTANCE },

    [MAPDECOR_301] = { .assetID      = DECOR_ASSET_FallingWater,
                       .flags        = DECOR_FLAG_4 | DECOR_FLAG_PREPEND,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x5D,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 0,
                       .type         = DECOR_COMMONTYPE_ANIMATED_INSTANCE },

    [MAPDECOR_302] = { .assetID      = DECOR_ASSET_FallingWater,
                       .flags        = DECOR_FLAG_4 | DECOR_FLAG_PREPEND,
                       .animID       = 1,
                       .palAnimID    = 1,
                       .palAnimFlags = 0x5D,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 1,
                       .type         = DECOR_COMMONTYPE_ANIMATED_INSTANCE },

    [MAPDECOR_303] = { .assetID      = DECOR_ASSET_FallingWater,
                       .flags        = DECOR_FLAG_4 | DECOR_FLAG_PREPEND,
                       .animID       = 2,
                       .palAnimID    = 2,
                       .palAnimFlags = 0x5D,
                       .oamOrder     = DECOR_DRAWORDER_NONE,
                       .spriteID     = 2,
                       .type         = DECOR_COMMONTYPE_ANIMATED_INSTANCE },

    [MAPDECOR_304] = { .assetID      = DECOR_ASSET_LeafWater,
                       .flags        = DECOR_FLAG_4 | DECOR_FLAG_PREPEND,
                       .animID       = 0,
                       .palAnimID    = 0,
                       .palAnimFlags = 0x5F,
                       .oamOrder     = DECOR_DRAWORDER_25,
                       .spriteID     = 3,
                       .type         = DECOR_COMMONTYPE_ANIMATED_INSTANCE },
};

static s8 sIceSparkleOffsetTable[16] = {
    1,   -52, // [X, Y]
    -5,  -44, // [X, Y]
    15,  -32, // [X, Y]
    -2,  -30, // [X, Y]
    19,  -23, // [X, Y]
    -5,  -21, // [X, Y]
    14,  -6,  // [X, Y]
    -13, -4   // [X, Y]
};

// --------------------
// FUNCTIONS
// --------------------

RUSH_INLINE const struct DecorAsset *GetDecorAsset(u8 id)
{
    return &decorAssets[id];
}

void DecorationSys__Create(void)
{
    if (sDecorationSysWorkSingleton != NULL)
        return;

    Task *task = TaskCreate(DecorationSys__Main, DecorationSys__Destructor, TASK_FLAG_NONE, 0, TASK_PRIORITY_UPDATE_LIST_START + 0x1500, TASK_GROUP(3), DecorationSys);
    if (task == HeapNull)
        return;

    DecorationSys *work = TaskGetWork(task, DecorationSys);
    TaskInitWork8(work);

    sDecorationSysWorkSingleton = work;
}

StageDecoration *DecorationSys__Construct(size_t structSize, MapDecor *mapDecor, fx32 x, fx32 y, BOOL prepend)
{
    if (structSize < sizeof(StageDecoration))
        structSize = sizeof(StageDecoration);

    StageDecoration *work = HeapAllocHead(HEAP_SYSTEM, structSize);
    MI_CpuClear8(work, structSize);

    if (prepend)
        DecorationSys__AddEntry_Head(work);
    else
        DecorationSys__AddEntry_Tail(work);

    DecorationSys__InitMapDecor(work, mapDecor, x, y);

    return work;
}

void DecorationSys__DestroyDecor(StageDecoration *work)
{
    if (work == NULL)
        return;

    if (work->destructor != NULL)
        work->destructor(work);

    DecorationSys__RemoveEntry(work);
    HeapFree(HEAP_SYSTEM, work);
}

void DecorationSys__Release(void)
{
    if (sDecorationSysWorkSingleton == NULL)
        return;

    StageDecoration *decor = sDecorationSysWorkSingleton->listStart;
    while (decor != NULL)
    {
        StageDecoration *next = decor->next;
        DecorationSys__DestroyDecor(decor);
        decor = next;
    }
}

StageDecoration *DecorationSys__CreateTempDecoration(s32 type, fx32 x, fx32 y)
{
    StageDecoration *work = NULL;

    s32 slot = DecorationSys__GetNextTempSlot();
    if (slot < DECORATIONSYS_TEMPLIST_SIZE)
    {
        sTempDecorList[slot].x  = -1;
        sTempDecorList[slot].y  = -1;
        sTempDecorList[slot].id = type;

        work = stageDecorationSpawnList[type](&sTempDecorList[slot], x, y, 0);
        if (work == NULL)
            DecorationSys__ReleaseTempDecor(&sTempDecorList[slot]);
    }

    return work;
}

StageDecoration *DecorationSys__CreateCommonDecor2D(MapDecor *mapDecor, fx32 x, fx32 y, s32 type)
{
    DecorationCommon2D *work;
    const struct DecorConfig *config;
    const struct DecorAsset *asset;

    config = &sDecorInfo[mapDecor->id];

    BOOL prepend = (config->flags & DECOR_FLAG_PREPEND) != 0;

    asset = GetDecorAsset(config->assetID);

    work = (DecorationCommon2D *)DecorationSys__Construct(sizeof(DecorationCommon2D), mapDecor, x, y, prepend);

    work->decorWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
    work->decorWork.objWork.flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;

    if ((config->flags & DECOR_FLAG_4) != 0 && (config->flags & DECOR_FLAG_10) == 0)
    {
        ObjObjectAction2dBACLoad(&work->decorWork.objWork, &work->animator, asset->path, &sDecorFileList[asset->fileID], gGameArchiveStage, OBJ_DATA_GFX_AUTO);
        ObjActionAllocSpritePalette(&work->decorWork.objWork, config->palAnimID, config->palAnimFlags);
        StageTask__SetAnimation(&work->decorWork.objWork, config->animID);
    }
    else
    {
        if ((config->flags & DECOR_FLAG_40) == 0)
        {
            ObjObjectAction2dBACLoad(&work->decorWork.objWork, &work->animator, asset->path, &sDecorFileList[asset->fileID], gGameArchiveStage, OBJ_DATA_GFX_NONE);
            ObjActionAllocSpritePalette(&work->decorWork.objWork, config->palAnimID, config->palAnimFlags);
            ObjObjectActionAllocSprite(&work->decorWork.objWork, Sprite__GetSpriteSize2FromAnim(work->animator.fileWork->fileData, config->animID),
                                       &sDecorSpriteRefList[config->spriteID]);
            StageTask__SetAnimation(&work->decorWork.objWork, config->animID);

            AnimatorSpriteDS *ani = &work->decorWork.objWork.obj_2d->ani;
            if ((sDecorSpriteRefList[config->spriteID].engineRef[GRAPHICS_ENGINE_A].referenceCount & OBJDATA_FLAG_REFCOUNT_MASK) == 1)
            {
                ani->work.flags |= ANIMATOR_FLAG_UNCOMPRESSED_PALETTES | ANIMATOR_FLAG_UNCOMPRESSED_PIXELS;
                AnimatorSpriteDS__ProcessAnimationFast(ani);
                StageTask__SetAnimation(&work->decorWork.objWork, config->animID);
            }
            ani->work.flags |= ANIMATOR_FLAG_DISABLE_PALETTES | ANIMATOR_FLAG_DISABLE_SPRITE_PARTS;
        }
    }

    if ((config->flags & (DECOR_FLAG_40 | DECOR_FLAG_4)) != 0)
        work->decorWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    else
        work->decorWork.objWork.displayFlag |= DISPLAY_FLAG_PAUSED;

    if ((config->flags & DECOR_FLAG_FLIP_X) != 0)
        work->decorWork.objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;

    if ((config->flags & DECOR_FLAG_FLIP_Y) != 0)
        work->decorWork.objWork.displayFlag |= DISPLAY_FLAG_FLIP_Y;

    u8 priority;
    if ((config->flags & DECOR_FLAG_LOW_PRIORITY) != 0)
    {
        priority = SPRITE_PRIORITY_0;
    }
    else if ((config->flags & DECOR_FLAG_HIGH_PRIORITY) != 0)
    {
        priority = SPRITE_PRIORITY_3;
    }
    else
    {
        priority = SPRITE_PRIORITY_2;
    }

    StageTask__SetAnimatorOAMOrder(&work->decorWork.objWork, SPRITE_ORDER_25 + config->oamOrder);
    StageTask__SetAnimatorPriority(&work->decorWork.objWork, priority);

    if (DecorationSys__initTable[config->type] != NULL)
        DecorationSys__initTable[config->type](&work->decorWork);

    return &work->decorWork;
}

StageDecoration *DecorationSys__CreateCommonDecor3D(MapDecor *mapDecor, fx32 x, fx32 y, s32 type)
{
    DecorationCommon3D *work;
    const struct DecorConfig *config;
    const struct DecorConfig *config2D;
    const struct DecorAsset *asset;
    const struct DecorAsset *asset2D;

    config   = &sDecorInfo[mapDecor->id];
    asset    = &decorAssets[config->assetID];
    config2D = &decorInfo3D[config->palAnimFlags];
    asset2D  = &decorAssets[config2D->assetID];

    BOOL prepend = (config->flags & DECOR_FLAG_PREPEND) != 0;

    work = (DecorationCommon3D *)DecorationSys__Construct(sizeof(DecorationCommon3D), mapDecor, x, y, prepend);

    work->decorWork.objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
    work->decorWork.objWork.flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;

    if ((config->flags & DECOR_FLAG_4) != 0 && (config->flags & DECOR_FLAG_10) == 0)
    {
        ObjObjectAction3dBACLoad(&work->decorWork.objWork, &work->animator3D, asset->path, OBJ_DATA_GFX_AUTO, OBJ_DATA_GFX_AUTO, &sDecorFileList[asset->fileID], gGameArchiveStage);
        StageTask__SetAnimation(&work->decorWork.objWork, config->animID);

        ObjObjectAction2dBACLoad(&work->decorWork.objWork, &work->animator2D, asset2D->path, &sDecorFileList[asset2D->fileID], gGameArchiveStage, OBJ_DATA_GFX_AUTO);
        ObjActionAllocSpritePalette(&work->decorWork.objWork, config2D->palAnimID, config2D->palAnimFlags);
        DecorationSys__SetAnimation(&work->decorWork, config2D->animID);
    }
    else
    {
        ObjObjectAction3dBACLoad(&work->decorWork.objWork, &work->animator3D, asset->path, OBJ_DATA_GFX_NONE, OBJ_DATA_GFX_NONE, &sDecorFileList[asset->fileID], gGameArchiveStage);
        ObjObjectActionAllocTexture(&work->decorWork.objWork, Sprite__GetTextureSizeFromAnim(work->animator3D.fileWork->fileData, config->animID),
                                    Sprite__GetPaletteSizeFromAnim(work->animator3D.fileWork->fileData, config->animID), (OBS_TEXTURE_REF *)&sDecorSpriteRefList[config->spriteID]);
        StageTask__SetAnimation(&work->decorWork.objWork, config->animID);

        AnimatorSprite3D *ani3D = &work->decorWork.objWork.obj_2dIn3d->ani;
        if ((sDecorSpriteRefList[config->spriteID].engineRef[0].referenceCount & OBJDATA_FLAG_REFCOUNT_MASK) == 1)
        {
            ani3D->animatorSprite.flags |= ANIMATOR_FLAG_UNCOMPRESSED_PALETTES | ANIMATOR_FLAG_UNCOMPRESSED_PIXELS;
            AnimatorSprite3D__ProcessAnimationFast(ani3D);
            StageTask__SetAnimation(&work->decorWork.objWork, config->animID);
        }
        ani3D->animatorSprite.flags |= ANIMATOR_FLAG_DISABLE_PALETTES | ANIMATOR_FLAG_DISABLE_SPRITE_PARTS;

        ObjObjectAction2dBACLoad(&work->decorWork.objWork, &work->animator2D, asset->path, &sDecorFileList[asset2D->fileID], gGameArchiveStage, OBJ_DATA_GFX_NONE);
        ObjActionAllocSpritePalette(&work->decorWork.objWork, config2D->palAnimID, config2D->palAnimFlags);
        ObjObjectActionAllocSprite(&work->decorWork.objWork, Sprite__GetSpriteSize2FromAnim(work->animator2D.fileWork->fileData, config2D->animID),
                                   &sDecorSpriteRefList[config2D->spriteID]);
        DecorationSys__SetAnimation(&work->decorWork, config2D->animID);

        AnimatorSpriteDS *ani = &work->decorWork.objWork.obj_2d->ani;
        if ((sDecorSpriteRefList[config2D->spriteID].engineRef[0].referenceCount & OBJDATA_FLAG_REFCOUNT_MASK) == 1)
        {
            ani->work.flags |= ANIMATOR_FLAG_UNCOMPRESSED_PALETTES | ANIMATOR_FLAG_UNCOMPRESSED_PIXELS;
            AnimatorSpriteDS__ProcessAnimationFast(ani);
            DecorationSys__SetAnimation(&work->decorWork, config2D->animID);
        }
        ani->work.flags |= ANIMATOR_FLAG_DISABLE_PALETTES | ANIMATOR_FLAG_DISABLE_SPRITE_PARTS;
    }

    if ((config->flags & DECOR_FLAG_4) != 0)
        work->decorWork.objWork.displayFlag |= DISPLAY_FLAG_DISABLE_LOOPING;
    else
        work->decorWork.objWork.displayFlag |= DISPLAY_FLAG_PAUSED;

    if ((config->flags & DECOR_FLAG_FLIP_X) != 0)
        work->decorWork.objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;

    if ((config->flags & DECOR_FLAG_FLIP_Y) != 0)
        work->decorWork.objWork.displayFlag |= DISPLAY_FLAG_FLIP_Y;

    u8 priority;
    if ((config2D->flags & DECOR_FLAG_LOW_PRIORITY) != 0)
    {
        priority = SPRITE_PRIORITY_0;
    }
    else if ((config2D->flags & DECOR_FLAG_HIGH_PRIORITY) != 0)
    {
        priority = SPRITE_PRIORITY_3;
    }
    else
    {
        priority = SPRITE_PRIORITY_2;
    }

    StageTask__SetAnimatorOAMOrder(&work->decorWork.objWork, SPRITE_ORDER_25 + config2D->oamOrder);
    StageTask__SetAnimatorPriority(&work->decorWork.objWork, priority);

    if (DecorationSys__initTable[config->type] != NULL)
        DecorationSys__initTable[config->type](&work->decorWork);

    return &work->decorWork;
}

StageDecoration *DecorationSys__CreateBubbleEmitter(MapDecor *mapDecor, fx32 x, fx32 y, s32 type)
{
    StageDecoration *work = DecorationSys__Construct(sizeof(StageDecoration), mapDecor, x, y, 0);

    work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
    work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    work->objWork.flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;

    SetTaskState(&work->objWork, DecorationSys__State_BubbleEmitter_Active);
    return work;
}

void DecorationSys__Destructor(Task *task)
{
    UNUSED(task);

    if (sDecorationSysWorkSingleton == NULL)
        return;

    DecorationSys__Release();
    sDecorationSysWorkSingleton = NULL;
}

void DecorationSys__Main(void)
{
    StageDecoration *decor = sDecorationSysWorkSingleton->listStart;
    while (decor != NULL)
    {
        StageDecoration *next = decor->next;
        DecorationSys__Decor_Main(decor);
        decor = next;
    }
}

void DecorationSys__Decor_Main(StageDecoration *work)
{
    if (IsStageTaskDestroyed(&work->objWork))
    {
        DecorationSys__DestroyDecor(work);
        return;
    }

    if (IsStageTaskDestroyQueued(&work->objWork))
    {
        DestroyStageTask(&work->objWork);
        return;
    }

    if ((work->objWork.flag & STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT) == 0)
    {
        if (work->objWork.ppViewCheck != NULL)
        {
            if (work->objWork.ppViewCheck(&work->objWork))
            {
                DestroyStageTask(&work->objWork);
                return;
            }
        }
    }

    if (work->objWork.parentObj != NULL && IsStageTaskDestroyed(work->objWork.parentObj))
    {
        if ((work->objWork.flag & STAGE_TASK_FLAG_NO_DESTROY_WITH_PARENT) == 0)
        {
            DestroyStageTask(&work->objWork);
            work->objWork.parentObj = NULL;
            return;
        }

        work->objWork.parentObj = NULL;
    }

    if (!ObjectPauseCheck(work->objWork.flag))
    {
        if ((work->objWork.flag & STAGE_TASK_FLAG_DISABLE_STATE) == 0)
        {
            if (work->objWork.state != NULL)
            {
                ((StageDecorState)work->objWork.state)(work);
            }
        }

        if ((work->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT) == 0)
        {
            if (work->objWork.ppMove != NULL)
                ((StageDecorMoveFunc)work->objWork.ppMove)(work);
            else
                StageTask__Move(&work->objWork);
        }
    }

    if (!IsStageTaskDestroyed(&work->objWork))
    {
        if (work->objWork.ppOut == NULL || (work->objWork.displayFlag & DISPLAY_FLAG_USE_DEFAULT_DRAW) != 0)
            DecorationSys__Draw(work);

        if (work->objWork.ppOut != NULL)
            ((StageDecorOutFunc)work->objWork.ppOut)(work);
    }

    if (!ObjectPauseCheck(work->objWork.flag))
    {
        if (work->objWork.ppCollide != NULL)
        {
            ((StageDecorCollideFunc)work->objWork.ppCollide)(work);
        }
        else
        {
            for (s32 c = 0; c < STAGETASK_COLLIDER_COUNT; c++)
            {
                if (work->objWork.colliderList[c] != NULL)
                    StageTask__HandleCollider(&work->objWork, work->objWork.colliderList[c]);
            }
        }

        work->objWork.prevOffset.x = work->objWork.offset.x;
        work->objWork.prevOffset.y = work->objWork.offset.y;
        work->objWork.prevOffset.z = work->objWork.offset.z;

        work->objWork.offset.x = 0;
        work->objWork.offset.y = 0;
        work->objWork.offset.z = 0;

        work->objWork.flow.x = 0;
        work->objWork.flow.y = 0;
        work->objWork.flow.z = 0;
    }
}

void DecorationSys__Draw(StageDecoration *work)
{
    if (work->objWork.obj_2d != NULL)
    {
        StageDisplayFlags displayFlag;
        if (work->objWork.obj_3d != NULL || work->objWork.obj_3des != NULL || work->objWork.obj_2dIn3d != NULL)
            displayFlag = work->objWork.displayFlag;

        StageTask__Draw2D(&work->objWork, &work->objWork.obj_2d->ani);

        if (work->objWork.obj_3d != NULL || work->objWork.obj_3des != NULL || work->objWork.obj_2dIn3d != NULL)
            work->objWork.displayFlag = displayFlag;
    }

    if (work->objWork.obj_2dIn3d != NULL)
        StageTask__Draw3D(&work->objWork, &work->objWork.obj_2dIn3d->ani.work);
}

void DecorationSys__ReleaseDecor(StageDecoration *work)
{
    ObjObjectActionReleaseGfxRefs(&work->objWork);

    if (work->objWork.obj_2d != NULL)
    {
        ObjDrawReleaseSpritePalette(work->objWork.obj_2d->ani.cParam[0].palette);

        if (work->objWork.obj_2d->fileWork != NULL)
        {
            ObjDataRelease(work->objWork.obj_2d->fileWork);
        }
        else if (work->objWork.obj_2d->ani.work.fileData != NULL && (work->objWork.flag & STAGE_TASK_FLAG_DISABLE_OBJ_2D_RELEASE) == 0)
        {
            HeapFree(HEAP_USER, work->objWork.obj_2d->ani.work.fileData);
        }
    }

    if (work->objWork.obj_2dIn3d != NULL)
    {
        if (work->objWork.obj_2dIn3d->fileWork != NULL)
        {
            ObjDataRelease(work->objWork.obj_2dIn3d->fileWork);
            work->objWork.obj_2dIn3d->fileData = NULL;
        }
        else if (work->objWork.obj_2dIn3d->fileData != NULL && (work->objWork.obj_2dIn3d->flags & 1) == 0)
        {
            HeapFree(HEAP_USER, work->objWork.obj_2dIn3d->fileData);
            work->objWork.obj_2dIn3d->fileData = NULL;
        }
    }
}

void DecorationSys__InitMapDecor(StageDecoration *work, MapDecor *mapDecor, fx32 x, fx32 y)
{
    SetTaskSpriteCallback(&work->objWork, DecorationSys__SpriteCallback_Default);
    SetDecorCollideFunc(&work->objWork, DecorationSys__Collide_Default);
    SetTaskViewCheckFunc(&work->objWork, StageTask__ViewCheck_Default);

    work->originPos.x        = x;
    work->originPos.y        = y;
    work->objWork.position.x = x;
    work->objWork.position.y = y;

    work->objWork.scale.x = work->objWork.scale.y = work->objWork.scale.z = FLOAT_TO_FX32(1.0);
    work->objWork.objType                                                 = STAGE_OBJ_TYPE_DECORATION;

    work->objWork.gravityStrength  = FLOAT_TO_FX32(0.1640625);
    work->objWork.terminalVelocity = FLOAT_TO_FX32(15.0);

    work->objWork.flag |= STAGE_TASK_FLAG_ON_PLANE_B;
    work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_OBJ_COLLISIONS;

    StageTask__SetHitbox(&work->objWork, -2, -6, 2, 0);
    ObjRect__SetGroupFlags(&work->rect[0], 2, 1);
    ObjRect__SetAttackStat(&work->rect[0], OBS_RECT_WORK_ATTR_NONE, OBS_RECT_HITPOWER_VULNERABLE);
    ObjRect__SetDefenceStat(&work->rect[0], OBS_RECT_ATTR_NO_HIT(OBS_RECT_WORK_ATTR_BODY), OBS_RECT_DEFPOWER_DEFAULT);
    work->rect[0].flag &= ~OBS_RECT_WORK_FLAG_ENABLED;

    if (mapDecor != NULL)
    {
        work->mapDecor    = mapDecor;
        work->mapDecor->x = MAPOBJECT_DESTROYED;
    }

    work->objWork.viewOutOffset = 264 - GameDecoration__ViewOffsetTable[mapDecor->id];
    work->destructor            = DecorationSys__Destructor_Common;
}

void DecorationSys__Destructor_Common(StageDecoration *work)
{
    MapDecor *mapDecor = work->mapDecor;
    if (mapDecor != NULL && mapDecor->x == MAPOBJECT_DESTROYED && mapDecor->y == MAPOBJECT_DESTROYED)
    {
        DecorationSys__ReleaseTempDecor(mapDecor);
    }
    else
    {
        if ((work->flags & 0x10000) == 0 && mapDecor != NULL)
            mapDecor->x = FX32_TO_WHOLE(work->originPos.x);
    }

    DecorationSys__ReleaseDecor(work);
}

void DecorationSys__AddEntry_Tail(StageDecoration *work)
{
    if (sDecorationSysWorkSingleton->listEnd != NULL)
    {
        sDecorationSysWorkSingleton->listEnd->next = work;
        work->prev                                 = sDecorationSysWorkSingleton->listEnd;
        work->next                                 = NULL;
        sDecorationSysWorkSingleton->listEnd       = work;
    }
    else
    {
        sDecorationSysWorkSingleton->listEnd   = work;
        sDecorationSysWorkSingleton->listStart = sDecorationSysWorkSingleton->listEnd;

        work->next = NULL;
        work->prev = NULL;
    }
}

void DecorationSys__AddEntry_Head(StageDecoration *work)
{
    if (sDecorationSysWorkSingleton->listStart != NULL)
    {
        sDecorationSysWorkSingleton->listStart->prev = work;
        work->next                                   = sDecorationSysWorkSingleton->listStart;
        work->prev                                   = NULL;
        sDecorationSysWorkSingleton->listStart       = work;
    }
    else
    {
        sDecorationSysWorkSingleton->listEnd   = work;
        sDecorationSysWorkSingleton->listStart = sDecorationSysWorkSingleton->listEnd;
        work->next                             = NULL;
        work->prev                             = NULL;
    }
}

void DecorationSys__RemoveEntry(StageDecoration *work)
{
    StageDecoration *prev = work->prev;
    if (prev != NULL)
        prev->next = work->next;
    else
        sDecorationSysWorkSingleton->listStart = work->next;

    StageDecoration *next = work->next;
    if (next != NULL)
        next->prev = work->prev;
    else
        sDecorationSysWorkSingleton->listEnd = work->prev;
}

void DecorationSys__SpriteCallback_Default(BACFrameGroupBlock_Hitbox *block, AnimatorSprite *animator, StageDecoration *work)
{
    if (block->header.blockID == SPRITE_BLOCK_CALLBACK2)
    {
        switch (block->id)
        {
            case 0:
                work->rect[block->id].parent = &work->objWork;
                ObjRect__SetBox2D(&work->rect[block->id].rect, block->hitbox.left, block->hitbox.top, block->hitbox.right, block->hitbox.bottom);
                break;
        }
    }
}

void DecorationSys__Collide_Default(StageDecoration *work)
{
    if (!IsStageTaskDestroyedAny(&work->objWork))
    {
        if (work->rect[0].parent != NULL)
            StageTask__HandleCollider(&work->objWork, work->rect);
    }
}

s16 DecorationSys__GetNextTempSlot(void)
{
    s16 slot = 0;

    for (slot = 0; slot < DECORATIONSYS_TEMPLIST_SIZE; slot++)
    {
        if ((sTempDecorBitfield[slot >> 5] & (1 << (slot & 0x1F))) == 0)
        {
            sTempDecorBitfield[slot >> 5] |= (1 << (slot & 0x1F));
            return slot;
        }
    }

    return slot;
}

void DecorationSys__ReleaseTempDecor(MapDecor *mapDecor)
{
    u32 slot = FX_DivS32((size_t)mapDecor - (size_t)sTempDecorList, 4);

    sTempDecorBitfield[slot >> 5] &= ~(1 << (slot & 0x1F));
}

void DecorationSys__State_BubbleEmitter_Active(StageDecoration *work)
{
    work->objWork.userTimer--;
    if (work->objWork.userTimer <= 0)
    {
        EffectWaterBubble__Create(work->objWork.position.x + FX32_FROM_WHOLE((mtMathRandRepeat(8) - 3)), work->objWork.position.y - FLOAT_TO_FX32(4.0), (u16)mtMathRandRepeat(2),
                                  mapCamera.camera[0].waterLevel);

        work->objWork.userTimer = mtMathRandRepeat(64) + 8;
    }
}

NONMATCH_FUNC void DecorationSys__InitCmn_Breakable(StageDecoration *work)
{
    // https://decomp.me/scratch/HeuQt -> 85.54%
#ifdef NON_MATCHING
    s32 id;

    if (work->mapDecor->id >= MAPDECOR_195 && work->mapDecor->id <= MAPDECOR_202)
    {
        id = work->mapDecor->id - MAPDECOR_195;
    }
    else if (work->mapDecor->id >= MAPDECOR_217 && work->mapDecor->id <= MAPDECOR_220)
    {
        id = work->mapDecor->id - MAPDECOR_209;
    }
    else if (work->mapDecor->id >= MAPDECOR_225 && work->mapDecor->id <= MAPDECOR_228)
    {
        id = work->mapDecor->id - MAPDECOR_213;
    }
    else if (work->mapDecor->id >= MAPDECOR_290 && work->mapDecor->id <= MAPDECOR_290)
    {
        id = work->mapDecor->id - MAPDECOR_274;
    }
    else
    {
        id = work->mapDecor->id - MAPDECOR_274;
    }

    id >>= 1;
    s8 left   = DecorationSys__rectList[id].left;
    s8 top    = DecorationSys__rectList[id].top;
    s8 right  = DecorationSys__rectList[id].right;
    s8 bottom = DecorationSys__rectList[id].bottom;
    ObjRect__SetBox2D(&work->rect[0].rect, left, top, right, bottom);

    work->rect[0].parent = &work->objWork;
    ObjRect__SetOnDefend(&work->rect[0], DecorationSys__OnDefend_Breakable);
    work->rect[0].flag |= OBS_RECT_WORK_FLAG_USE_ONENTER_BEHAVIOR | OBS_RECT_WORK_FLAG_ENABLED;
    work->objWork.flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
#else
    // clang-format off
	stmdb sp!, {r3, r4, lr}
	sub sp, sp, #4
	mov r4, r0
	ldr r0, [r4, #0x20c]
	ldrh r1, [r0, #2]
	cmp r1, #0xc3
	blo _021538F8
	cmp r1, #0xca
	subls r0, r1, #0xc3
	bls _02153934
_021538F8:
	cmp r1, #0xd9
	blo _0215390C
	cmp r1, #0xdc
	subls r0, r1, #0xd1
	bls _02153934
_0215390C:
	cmp r1, #0xe1
	blo _02153920
	cmp r1, #0xe4
	subls r0, r1, #0xd5
	bls _02153934
_02153920:
	ldr r0, =0x00000122
	cmp r1, r0
	sub r0, r0, #0x234
	addhs r0, r1, r0
	addlo r0, r1, r0
_02153934:
	mov r0, r0, asr #1
	ldr r3, =DecorationSys__rectList+3
	mov lr, r0, lsl #2
	ldr r1, =DecorationSys__rectList
	ldr r2, =DecorationSys__rectList+1
	ldr r0, =DecorationSys__rectList+2
	ldrsb ip, [r3, lr]
	ldrsb r1, [r1, lr]
	ldrsb r2, [r2, lr]
	ldrsb r3, [r0, lr]
	add r0, r4, #0x168
	str ip, [sp]
	bl ObjRect__SetBox2D
	ldr r0, =DecorationSys__OnDefend_Breakable
	str r4, [r4, #0x184]
	str r0, [r4, #0x18c]
	ldr r0, [r4, #0x180]
	orr r0, r0, #4
	orr r0, r0, #0x400
	str r0, [r4, #0x180]
	ldr r0, [r4, #0x18]
	bic r0, r0, #2
	str r0, [r4, #0x18]
	add sp, sp, #4
	ldmia sp!, {r3, r4, pc}

// clang-format on
#endif
}

NONMATCH_FUNC void DecorationSys__OnDefend_Breakable(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
    // https://decomp.me/scratch/RBMiX -> 44.25%
#ifdef NON_MATCHING
    StageDecoration *decor = (StageDecoration *)rect2->parent;
    Player *player         = (Player *)rect1->parent;

    if (decor == NULL || player == NULL)
        return;

    if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
        return;

    fx32 speed;
    if ((player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_USE_SLOPE_FORCES) != 0)
    {
        speed = MATH_ABS(player->objWork.groundVel);
    }
    else
    {
        speed = MATH_ABS(player->objWork.velocity.x) + MATH_ABS(player->objWork.velocity.y);
    }

    if (speed < player->spdThresholdDash)
    {
        ObjRect__FuncNoHit(rect1, rect2);
    }
    else
    {
        if ((player->playerFlag & PLAYER_FLAG_SUPERBOOST) != 0)
        {
            if (decor->mapDecor->id >= MAPDECOR_290)
            {
                fx32 baseVelX = player->objWork.move.x;
                fx32 baseVelY = player->objWork.move.y - 0x5000;
                for (s32 i = 0; i < 2; i++)
                {
                    // drawn from the random numbers in this order
                    u8 kind = mtMathRandRepeat(2);
                    fx32 velY = baseVelY - FX32_FROM_WHOLE(mtMathRandRepeat(4) + 4);
                    fx32 velX = baseVelX + FX32_FROM_WHOLE(ObjDispRandRange(-4, 4));
                    fx32 y = decor->objWork.position.y + FX32_FROM_WHOLE(mtMathRandRange2(-3, 5));
                    fx32 x = decor->objWork.position.x + FX32_FROM_WHOLE(mtMathRandRange2(-3, 5));
                    EffectBridgeDebris__Create(x, y, velX, velY, kind);
                }
            }
            else
            {
                fx32 baseVelX = player->objWork.move.x;
                fx32 baseVelY = player->objWork.move.y - 0x5000;
                for (s32 i = 0; i < 3; i++)
                {
                    // drawn from the random numbers in this order
                    u8 kind = _021876CC[mtMathRandRepeat(8)];
                    fx32 velY = baseVelY - mtMathRandRepeat(0x800);
                    fx32 velX = mtMathRandRange2(-0xFFF, 0x1001) + 2 * baseVelX;
                    fx32 y = decor->objWork.position.y + FX32_FROM_WHOLE(mtMathRandRange2(-3, 5));
                    fx32 x = decor->objWork.position.x + FX32_FROM_WHOLE(mtMathRandRange2(-3, 5));
                    EffectCoralDebris__Create(x, y, velX, velY, kind);
                }
            }
        }
        else if ((player->playerFlag & PLAYER_FLAG_BOOST) != 0)
        {
            if (decor->mapDecor->id >= MAPDECOR_290)
            {
                fx32 force = player->objWork.move.x >> 1;
                for (s32 i = 0; i < 2; i++)
                {
                    // drawn from the random numbers in this order
                    u8 kind = mtMathRandRepeat(2);
                    fx32 velY = -0x5000 - FX32_FROM_WHOLE(mtMathRandRepeat(4) + 3);
                    fx32 velX = force + FX32_FROM_WHOLE(ObjDispRandRange(-2, 2));
                    fx32 y = decor->objWork.position.y + FX32_FROM_WHOLE(mtMathRandRange2(-3, 5));
                    fx32 x = decor->objWork.position.x + FX32_FROM_WHOLE(mtMathRandRange2(-3, 5));
                    EffectBridgeDebris__Create(x, y, velX, velY, kind);

                    force = -force;
                }
            }
            else
            {
                fx32 force = player->objWork.move.x;
                for (s32 i = 0; i < 3; i++)
                {
                    // drawn from the random numbers in this order
                    u8 kind = _021876CC[mtMathRandRepeat(8)];
                    fx32 velY = -0x5000 - mtMathRandRepeat(0x800);
                    fx32 velX = force + mtMathRandRange2(-0xFFF, 0x1001);
                    fx32 y = decor->objWork.position.y + FX32_FROM_WHOLE(mtMathRandRange2(-3, 5));
                    fx32 x = decor->objWork.position.x + FX32_FROM_WHOLE(mtMathRandRange2(-3, 5));
                    EffectCoralDebris__Create(x, y, velX, velY, kind);

                    force = -force;
                }
            }
        }
        else
        {
            if (decor->mapDecor->id >= MAPDECOR_290)
            {
                fx32 force = player->objWork.move.x >> 2;
                for (s32 i = 0; i < 2; i++)
                {
                    // drawn from the random numbers in this order
                    u8 kind = mtMathRandRepeat(2);
                    fx32 velY = -0x3000 - FX32_FROM_WHOLE(mtMathRandRepeat(2) + 1);
                    fx32 velX = force + FX32_FROM_WHOLE(ObjDispRandRange(-2, 2));
                    fx32 y = decor->objWork.position.y + FX32_FROM_WHOLE(mtMathRandRange2(-3, 5));
                    fx32 x = decor->objWork.position.x + FX32_FROM_WHOLE(mtMathRandRange2(-3, 5));
                    EffectBridgeDebris__Create(x, y, velX, velY, kind);

                    force = -force;
                }
            }
            else
            {
                fx32 force = player->objWork.move.x >> 1;
                for (s32 i = 0; i < 3; i++)
                {
                    // drawn from the random numbers in this order
                    u8 kind = _021876CC[mtMathRandRepeat(8)];
                    fx32 velY = -0x3000 - mtMathRandRepeat(0x400);
                    fx32 velX = force + mtMathRandRange2(-0x7FF, 0x801);
                    fx32 y = decor->objWork.position.y + FX32_FROM_WHOLE(mtMathRandRange2(-3, 5));
                    fx32 x = decor->objWork.position.x + FX32_FROM_WHOLE(mtMathRandRange2(-3, 5));
                    EffectCoralDebris__Create(x, y, velX, velY, kind);

                    force = -force;
                }
            }
        }

        decor->objWork.flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
        decor->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
        decor->flags |= 0x10000;
        decor->objWork.flag |= STAGE_TASK_FLAG_DESTROY_NEXT_FRAME;
    }
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x24
	ldr r4, [r1, #0x1c]
	ldr r2, [r0, #0x1c]
	cmp r4, #0
	cmpne r2, #0
	addeq sp, sp, #0x24
	ldmeqia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldrh r3, [r2, #0]
	cmp r3, #1
	addne sp, sp, #0x24
	ldmneia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r3, [r2, #0x1c]
	tst r3, #0x40
	beq _021539FC
	ldr r5, [r2, #0xc8]
	cmp r5, #0
	rsblt r5, r5, #0
	b _02153A18
_021539FC:
	ldr r3, [r2, #0x9c]
	ldr r5, [r2, #0x98]
	cmp r3, #0
	rsblt r3, r3, #0
	cmp r5, #0
	rsblt r5, r5, #0
	add r5, r5, r3
_02153A18:
	ldr r3, [r2, #0x64c]
	cmp r5, r3
	bge _02153A30
	bl ObjRect__FuncNoHit
	add sp, sp, #0x24
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}
_02153A30:
	ldr r0, [r2, #0x5d8]
	tst r0, #0x80
	beq _02153C1C
	ldr r1, [r4, #0x20c]
	ldr r0, =0x00000122
	ldrh r1, [r1, #2]
	cmp r1, r0
	ldr r0, [r2, #0xc0]
	blo _02153B34
	sub r0, r0, #0x5000
	ldr r6, [r2, #0xbc]
	ldr r10, =_mt_math_rand
	ldr r7, =0x00196225
	ldr r8, =0x3C6EF35F
	ldr r9, =_obj_disp_rand
	str r0, [sp, #4]
	mov r5, #0
_02153A74:
	ldr r1, [r10, #0]
	ldr r2, [r9, #0]
	mla r0, r1, r7, r8
	mla r3, r0, r7, r8
	mla r1, r3, r7, r8
	mla r11, r2, r7, r8
	mla r2, r1, r7, r8
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov ip, r3, lsr #0x10
	mov r3, r1, lsr #0x10
	mov r1, ip, lsl #0x10
	mov ip, r3, lsl #0x10
	mov r3, r1, lsr #0x10
	mov r1, ip, lsr #0x10
	and r1, r1, #7
	and r3, r3, #3
	and r0, r0, #1
	str r11, [r9]
	str r2, [r10]
	str r0, [sp]
	ldr r2, [r10, #0]
	ldr r0, [r9, #0]
	mov r11, r2, lsr #0x10
	mov r2, r0, lsr #0x10
	mov r0, r11, lsl #0x10
	mov r2, r2, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r2, r2, lsr #0x10
	and r0, r0, #7
	and r2, r2, #6
	rsb r2, r2, #3
	ldr r11, [r4, #0x48]
	sub r1, r1, #3
	add r1, r11, r1, lsl #12
	ldr ip, [r4, #0x44]
	sub r0, r0, #3
	ldr r11, [sp, #4]
	add r3, r3, #4
	add r0, ip, r0, lsl #12
	add r2, r6, r2, lsl #12
	sub r3, r11, r3, lsl #12
	bl EffectBridgeDebris__Create
	add r5, r5, #1
	cmp r5, #2
	blt _02153A74
	b _02153FD8
_02153B34:
	sub r6, r0, #0x5000
	ldr r0, =0x00001FFF
	ldr r5, [r2, #0xbc]
	rsb r0, r0, #0x1000
	str r0, [sp, #0xc]
	ldr r0, =0x00001FFF
	ldr r10, =_mt_math_rand
	sub r0, r0, #0x1800
	ldr r8, =0x00196225
	ldr r9, =0x3C6EF35F
	mov r7, #0
	str r0, [sp, #8]
_02153B64:
	ldr r0, [r10, #0]
	mla r3, r0, r8, r9
	mla r1, r3, r8, r9
	mov r0, r3, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r11, r0, lsr #0x10
	mov r0, r1, lsr #0x10
	mla r2, r1, r8, r9
	mov r3, r0, lsl #0x10
	ldr r0, =_021876CC
	and r1, r11, #7
	ldrb r0, [r0, r1]
	ldr r1, [sp, #8]
	and r1, r1, r3, lsr #16
	sub r3, r6, r1
	mov r1, r2, lsr #0x10
	mov r11, r1, lsl #0x10
	mla r1, r2, r8, r9
	ldr r2, =0x00001FFF
	and r11, r2, r11, lsr #16
	ldr r2, [sp, #0xc]
	add r2, r11, r2
	mov r11, r1, lsr #0x10
	mov r11, r11, lsl #0x10
	mov ip, r11, lsr #0x10
	mla r11, r1, r8, r9
	str r11, [r10]
	str r0, [sp]
	and r0, ip, #7
	sub r1, r0, #3
	ldr r0, [r10, #0]
	ldr ip, [r4, #0x48]
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #7
	ldr r11, [r4, #0x44]
	sub r0, r0, #3
	add r2, r2, r5, lsl #1
	add r1, ip, r1, lsl #12
	add r0, r11, r0, lsl #12
	bl EffectCoralDebris__Create
	add r7, r7, #1
	cmp r7, #3
	blt _02153B64
	b _02153FD8
_02153C1C:
	ldr r1, [r4, #0x20c]
	tst r0, #0x100
	ldr r0, =0x00000122
	ldrh r1, [r1, #2]
	mov r6, #0
	beq _02153E04
	cmp r1, r0
	ldr r7, =0x00196225
	blo _02153D1C
	ldr r0, [r2, #0xbc]
	mov r11, #0x5000
	ldr r10, =_mt_math_rand
	ldr r8, =0x3C6EF35F
	ldr r9, =_obj_disp_rand
	mov r5, r0, asr #1
	rsb r11, r11, #0
_02153C5C:
	ldr r1, [r10, #0]
	ldr r2, [r9, #0]
	mla r0, r1, r7, r8
	mla r3, r0, r7, r8
	mla r1, r3, r7, r8
	mla ip, r2, r7, r8
	mla r2, r1, r7, r8
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r3, r3, lsr #0x10
	mov r1, r1, lsr #0x10
	mov r3, r3, lsl #0x10
	mov r1, r1, lsl #0x10
	mov r3, r3, lsr #0x10
	mov r1, r1, lsr #0x10
	and r1, r1, #7
	and r3, r3, #3
	add r3, r3, #3
	and r0, r0, #1
	str ip, [r9]
	str r2, [r10]
	str r0, [sp]
	ldr r2, [r10, #0]
	ldr r0, [r9, #0]
	mov ip, r2, lsr #0x10
	mov r2, r0, lsr #0x10
	mov r0, ip, lsl #0x10
	mov r2, r2, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r2, r2, lsr #0x10
	and r0, r0, #7
	and r2, r2, #2
	rsb r2, r2, #1
	ldr lr, [r4, #0x44]
	sub r0, r0, #3
	ldr ip, [r4, #0x48]
	sub r1, r1, #3
	add r0, lr, r0, lsl #12
	add r1, ip, r1, lsl #12
	add r2, r5, r2, lsl #12
	sub r3, r11, r3, lsl #12
	bl EffectBridgeDebris__Create
	add r6, r6, #1
	cmp r6, #2
	rsb r5, r5, #0
	blt _02153C5C
	b _02153FD8
_02153D1C:
	ldr r0, =0x00001FFF
	mov r9, #0x5000
	rsb r0, r0, #0x1000
	str r0, [sp, #0x14]
	ldr r0, =0x00001FFF
	ldr r5, [r2, #0xbc]
	sub r0, r0, #0x1800
	ldr r10, =_mt_math_rand
	ldr r8, =0x3C6EF35F
	str r0, [sp, #0x10]
	rsb r9, r9, #0
_02153D48:
	ldr r0, [r10, #0]
	mla r3, r0, r7, r8
	mla r1, r3, r7, r8
	mov r0, r3, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r11, r0, lsr #0x10
	mov r0, r1, lsr #0x10
	mla r2, r1, r7, r8
	mov r3, r0, lsl #0x10
	ldr r0, =_021876CC
	and r1, r11, #7
	ldrb r0, [r0, r1]
	ldr r1, [sp, #0x10]
	and r1, r1, r3, lsr #16
	sub r3, r9, r1
	mov r1, r2, lsr #0x10
	mov r11, r1, lsl #0x10
	mla r1, r2, r7, r8
	ldr r2, =0x00001FFF
	and r11, r2, r11, lsr #16
	ldr r2, [sp, #0x14]
	add r2, r11, r2
	mov r11, r1, lsr #0x10
	mov r11, r11, lsl #0x10
	mov ip, r11, lsr #0x10
	mla r11, r1, r7, r8
	str r11, [r10]
	str r0, [sp]
	and r0, ip, #7
	sub r1, r0, #3
	ldr r0, [r10, #0]
	ldr ip, [r4, #0x48]
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #7
	ldr r11, [r4, #0x44]
	sub r0, r0, #3
	add r2, r5, r2
	add r1, ip, r1, lsl #12
	add r0, r11, r0, lsl #12
	bl EffectCoralDebris__Create
	add r6, r6, #1
	cmp r6, #3
	rsb r5, r5, #0
	blt _02153D48
	b _02153FD8
_02153E04:
	cmp r1, r0
	ldr r0, [r2, #0xbc]
	ldr r7, =0x00196225
	blo _02153EF4
	mov r5, r0, asr #2
	mov r0, #0x3000
	rsb r0, r0, #0
	ldr r10, =_mt_math_rand
	ldr r8, =0x3C6EF35F
	ldr r9, =_obj_disp_rand
	str r0, [sp, #0x18]
_02153E30:
	ldr r1, [r10, #0]
	ldr r2, [r9, #0]
	mla r0, r1, r7, r8
	mla r3, r0, r7, r8
	mla r1, r3, r7, r8
	mla r11, r2, r7, r8
	mla r2, r1, r7, r8
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov ip, r3, lsr #0x10
	mov r3, r1, lsr #0x10
	mov r1, ip, lsl #0x10
	mov ip, r3, lsl #0x10
	mov r3, r1, lsr #0x10
	mov r1, ip, lsr #0x10
	and r1, r1, #7
	and r3, r3, #1
	and r0, r0, #1
	str r11, [r9]
	str r2, [r10]
	str r0, [sp]
	ldr r2, [r10, #0]
	ldr r0, [r9, #0]
	mov r11, r2, lsr #0x10
	mov r2, r0, lsr #0x10
	mov r0, r11, lsl #0x10
	mov r2, r2, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r2, r2, lsr #0x10
	and r0, r0, #7
	and r2, r2, #2
	rsb r2, r2, #1
	ldr r11, [r4, #0x48]
	sub r1, r1, #3
	add r1, r11, r1, lsl #12
	ldr ip, [r4, #0x44]
	sub r0, r0, #3
	ldr r11, [sp, #0x18]
	add r3, r3, #1
	add r0, ip, r0, lsl #12
	add r2, r5, r2, lsl #12
	sub r3, r11, r3, lsl #12
	bl EffectBridgeDebris__Create
	add r6, r6, #1
	cmp r6, #2
	rsb r5, r5, #0
	blt _02153E30
	b _02153FD8
_02153EF4:
	mov r5, r0, asr #1
	ldr r0, =0x00000FFF
	mov r9, #0x3000
	rsb r0, r0, #0x800
	str r0, [sp, #0x20]
	ldr r0, =0x00000FFF
	ldr r10, =_mt_math_rand
	sub r0, r0, #0xc00
	ldr r8, =0x3C6EF35F
	str r0, [sp, #0x1c]
	rsb r9, r9, #0
_02153F20:
	ldr r0, [r10, #0]
	mla r3, r0, r7, r8
	mla r1, r3, r7, r8
	mov r0, r3, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r11, r0, lsr #0x10
	mov r0, r1, lsr #0x10
	mla r2, r1, r7, r8
	mov r3, r0, lsl #0x10
	ldr r0, =_021876CC
	and r1, r11, #7
	ldrb r0, [r0, r1]
	ldr r1, [sp, #0x1c]
	and r1, r1, r3, lsr #16
	sub r3, r9, r1
	mov r1, r2, lsr #0x10
	mov r11, r1, lsl #0x10
	mla r1, r2, r7, r8
	ldr r2, =0x00000FFF
	and r11, r2, r11, lsr #16
	ldr r2, [sp, #0x20]
	add r2, r11, r2
	mov r11, r1, lsr #0x10
	mov r11, r11, lsl #0x10
	mov ip, r11, lsr #0x10
	mla r11, r1, r7, r8
	str r11, [r10]
	str r0, [sp]
	and r0, ip, #7
	sub r1, r0, #3
	ldr r0, [r10, #0]
	ldr ip, [r4, #0x48]
	mov r0, r0, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	and r0, r0, #7
	ldr r11, [r4, #0x44]
	sub r0, r0, #3
	add r2, r5, r2
	add r1, ip, r1, lsl #12
	add r0, r11, r0, lsl #12
	bl EffectCoralDebris__Create
	add r6, r6, #1
	cmp r6, #3
	rsb r5, r5, #0
	blt _02153F20
_02153FD8:
	ldr r0, [r4, #0x18]
	orr r0, r0, #2
	str r0, [r4, #0x18]
	ldr r0, [r4, #0x20]
	orr r0, r0, #0x20
	str r0, [r4, #0x20]
	ldr r0, [r4, #0x218]
	orr r0, r0, #0x10000
	str r0, [r4, #0x218]
	ldr r0, [r4, #0x18]
	orr r0, r0, #8
	str r0, [r4, #0x18]
	add sp, sp, #0x24
	ldmia sp!, {r4, r5, r6, r7, r8, r9, r10, r11, pc}

// clang-format on
#endif
}

void DecorationSys__InitCmn_WhalePointCloud(StageDecoration *work)
{
    work->objWork.prevPosition.x = work->objWork.position.x - g_obj.camera[0].x;
    work->objWork.prevPosition.y = work->objWork.position.y - g_obj.camera[0].y;
    work->objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;

    SetTaskState(&work->objWork, DecorationSys__State_WhalePointCloud);
}

NONMATCH_FUNC void DecorationSys__State_WhalePointCloud(StageDecoration *work)
{
    // Will match when DecorationSys__offsetTable & DecorationSys__rangeTable are decompiled
#ifdef NON_MATCHING
    work->objWork.position.x = work->objWork.prevPosition.x + g_obj.camera[GRAPHICS_ENGINE_A].x;
    work->objWork.position.y = work->objWork.prevPosition.y + g_obj.camera[GRAPHICS_ENGINE_A].y;
    work->objWork.position.x = work->objWork.position.x + DecorationSys__offsetTable[work->mapDecor->id - MAPDECOR_261];

    fx32 range = FX32_FROM_WHOLE(DecorationSys__rangeTable[work->mapDecor->id - MAPDECOR_261]);
    if (work->objWork.position.x - g_obj.camera[GRAPHICS_ENGINE_A].x < -range)
    {
        work->objWork.position.x += FLOAT_TO_FX32(256.0) + (range << 1);
    }
    else if (work->objWork.position.x - g_obj.camera[GRAPHICS_ENGINE_A].x > range + FLOAT_TO_FX32(256.0))
    {
        work->objWork.position.x -= FLOAT_TO_FX32(256.0) + (range << 1);
    }

    work->objWork.prevPosition.x = work->objWork.position.x - g_obj.camera[0].x;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	ldr r2, =g_obj
	ldr r4, [r0, #0x8c]
	ldr r3, [r2, #0x2c]
	mvn r1, #0x104
	add r3, r4, r3
	str r3, [r0, #0x44]
	ldr r4, [r0, #0x90]
	ldr r3, [r2, #0x30]
	ldr ip, =DecorationSys__offsetTable
	add r3, r4, r3
	str r3, [r0, #0x48]
	ldr r3, [r0, #0x20c]
	ldr r4, [r0, #0x44]
	ldrh lr, [r3, #2]
	ldr r3, =DecorationSys__rangeTable
	add lr, lr, r1
	mov lr, lr, lsl #1
	ldrsh ip, [ip, lr]
	add r4, r4, ip
	str r4, [r0, #0x44]
	ldr ip, [r0, #0x20c]
	ldr r2, [r2, #0x2c]
	ldrh ip, [ip, #2]
	sub r2, r4, r2
	add r1, ip, r1
	mov r1, r1, lsl #1
	ldrsh r1, [r3, r1]
	mov r3, r1, lsl #0xc
	rsb r1, r3, #0
	cmp r2, r1
	bge _0215410C
	mov r1, r3, lsl #1
	ldr r2, [r0, #0x44]
	add r1, r1, #0x100000
	add r1, r2, r1
	str r1, [r0, #0x44]
	b _0215412C
_0215410C:
	add r1, r3, #0x100000
	cmp r2, r1
	ble _0215412C
	mov r1, r3, lsl #1
	ldr r2, [r0, #0x44]
	add r1, r1, #0x100000
	sub r1, r2, r1
	str r1, [r0, #0x44]
_0215412C:
	ldr r1, =g_obj
	ldr r2, [r0, #0x44]
	ldr r1, [r1, #0x2c]
	sub r1, r2, r1
	str r1, [r0, #0x8c]
	ldmia sp!, {r4, pc}

// clang-format on
#endif
}

void DecorationSys__InitCmn_GhostTreeFace(StageDecoration *work)
{
    s32 offset;
    if (work->mapDecor->id != MAPDECOR_134)
        offset = -FLOAT_TO_FX32(43.0);
    else
        offset = FLOAT_TO_FX32(43.0);

    // Spawn Eye
    StageDecoration *eye = DecorationSys__CreateTempDecoration(MAPDECOR_297, work->objWork.position.x + offset, work->objWork.position.y - FLOAT_TO_FX32(38.0));
    if (eye != NULL)
        eye->objWork.parentObj = &work->objWork;
}

void DecorationSys__InitCmn_GhostTreeEye(StageDecoration *work)
{
    work->objWork.userTimer = work->objWork.position.x;
    work->objWork.userWork  = work->objWork.position.y;
    work->objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;

    SetTaskState(&work->objWork, DecorationSys__State_GhostTreeEye);
}

void DecorationSys__State_GhostTreeEye(StageDecoration *work)
{
    fx32 localX = gPlayer->objWork.position.x - work->objWork.userTimer;
    fx32 localY = gPlayer->objWork.position.y - work->objWork.userWork;

    u16 angle     = FX_Atan2Idx(localY, localX);
    fx32 distance = MT_SQUARED(localX >> 6) + MT_SQUARED(localY >> 6);

    fx32 radius;
    if (distance > FLOAT_TO_FX32(64.0))
        radius = FLOAT_TO_FX32(4.0);
    else
        radius = FX_Div(4 * distance, FLOAT_TO_FX32(64.0));

    work->objWork.position.x = work->objWork.userTimer + MultiplyFX(radius, CosFX((u16)(s32)angle));
    work->objWork.position.y = work->objWork.userWork + MultiplyFX(radius, SinFX((u16)(s32)angle));
}

void DecorationSys__InitCmn_SkyBabylonFarCloud(StageDecoration *work)
{
    work->objWork.viewOutOffset = 145;
    SetDecorOutFunc(&work->objWork, DecorationSys__Draw_SkyBabylonFarCloud);
    work->objWork.userTimer = (u16)work->objWork.position.x;
}

void DecorationSys__Draw_SkyBabylonFarCloud(StageDecoration *work)
{
    work->objWork.userTimer = (s32)(u16)(work->objWork.userTimer + 256);
    work->objWork.offset.y  = MultiplyFX(0x7FFF, SinFX((s32)(u16)work->objWork.userTimer));

    if ((g_obj.flag & OBJECTMANAGER_FLAG_USE_DUAL_CAMERAS) != 0)
    {
        work->objWork.offset.x = (work->objWork.position.x - (g_obj.camera[0].x + FLOAT_TO_FX32(128.0))) >> 3;

        StageTask__Draw2D(&work->objWork, &work->objWork.obj_2d->ani);
    }
    else
    {
        work->objWork.offset.x = (work->objWork.position.x - (g_obj.camera[0].x + FLOAT_TO_FX32(128.0))) >> 3;

        work->objWork.obj_2d->ani.flags |= ANIMATORSPRITEDS_FLAG_DISABLE_B;
        StageTask__Draw2D(&work->objWork, &work->objWork.obj_2d->ani);
        work->objWork.offset.x = (work->objWork.position.x - (g_obj.camera[1].x + FLOAT_TO_FX32(128.0))) >> 3;
        work->objWork.obj_2d->ani.flags &= ~ANIMATORSPRITEDS_FLAG_DISABLE_B;

        work->objWork.obj_2d->ani.flags |= ANIMATORSPRITEDS_FLAG_DISABLE_A;
        StageTask__Draw2D(&work->objWork, &work->objWork.obj_2d->ani);
        work->objWork.obj_2d->ani.flags &= ~ANIMATORSPRITEDS_FLAG_DISABLE_A;
    }
}

void DecorationSys__InitCmn_SkyBabylonNearCloud(StageDecoration *work)
{
    work->objWork.userTimer = (u16)work->objWork.position.x;
    SetTaskState(&work->objWork, DecorationSys__State_SkyBabylonNearCloud);
}

void DecorationSys__State_SkyBabylonNearCloud(StageDecoration *work)
{
    work->objWork.userTimer = (s32)(u16)(work->objWork.userTimer + 256);
    work->objWork.offset.y  = MultiplyFX(0x3FFF, SinFX((s32)(u16)work->objWork.userTimer));
}

void DecorationSys__InitCmn_Icicle(StageDecoration *work)
{
    ObjRect__SetBox2D(&work->rect[0].rect, 0, -48, 32, 0);
    work->rect[0].parent = &work->objWork;
    ObjRect__SetOnDefend(&work->rect[0], DecorationSys__OnDefend_Icicle);
    work->rect[0].flag |= OBS_RECT_WORK_FLAG_USE_ONENTER_BEHAVIOR | OBS_RECT_WORK_FLAG_ENABLED;
    work->objWork.flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
}

void DecorationSys__OnDefend_Icicle(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
    StageDecoration *decor = (StageDecoration *)rect2->parent;
    Player *player         = (Player *)rect1->parent;

    if (decor != NULL && player != NULL && player->objWork.objType == STAGE_OBJ_TYPE_PLAYER)
    {
        decor->objWork.flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
        decor->objWork.moveFlag &= ~STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT;
        decor->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
    }
}

void DecorationSys__InitCmn_IceTree(StageDecoration *work)
{
    SetTaskState(&work->objWork, DecorationSys__State_IceTree);
}

void DecorationSys__State_IceTree(StageDecoration *work)
{
    work->objWork.userTimer--;
    if (work->objWork.userTimer <= 0)
    {
        u32 type = mtMathRandRepeat(8) << 1;

        EffectIceSparkles *sparkle = EffectIceSparkles__Create(work->objWork.position.x + FX32_FROM_WHOLE(sIceSparkleOffsetTable[type]),
                                                               work->objWork.position.y + FX32_FROM_WHOLE(sIceSparkleOffsetTable[type + 1]), 0, 0, 0);
        if (sparkle != NULL)
            StageTask__SetAnimatorPriority(&sparkle->objWork, work->objWork.obj_2d->ani.work.oamPriority);

        work->objWork.userTimer = mtMathRandRepeat(32) + 60;
    }
}

void DecorationSys__CreateTripleGrindRailLeaf(fx32 x, fx32 y, fx32 velX, fx32 velY, u32 anim)
{
    EffectGrind3Leaf *work = CreateEffect(EffectGrind3Leaf, 0);
    if (work == NULL)
        return;

    ObjObjectAction2dBACLoad(&work->objWork, &work->ani, "/act/ac_eff_grd3l_leaf.bac", GetObjectDataWork(OBJDATAWORK_158), gGameArchiveStage, OBJ_DATA_GFX_AUTO);
    ObjActionAllocSpritePalette(&work->objWork, 0, 19);
    StageTask__SetAnimatorOAMOrder(&work->objWork, SPRITE_ORDER_12);
    StageTask__SetAnimatorPriority(&work->objWork, SPRITE_PRIORITY_0);
    StageTask__SetAnimation(&work->objWork, anim);

    u32 dir = mtMathRand();
    if ((dir & DISPLAY_FLAG_FLIP_X) != 0)
        work->objWork.displayFlag |= DISPLAY_FLAG_FLIP_X;

    if ((dir & DISPLAY_FLAG_FLIP_Y) != 0)
        work->objWork.displayFlag |= DISPLAY_FLAG_FLIP_Y;

    work->objWork.position.x = x;
    work->objWork.position.y = y;
    work->objWork.velocity.x = velX;
    work->objWork.velocity.y = velY;
    work->objWork.gravityStrength >>= 2;
    work->objWork.terminalVelocity >>= 2;
    work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT | STAGE_TASK_MOVE_FLAG_HAS_GRAVITY;
    work->objWork.flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    InitEffectTaskViewCheck(&work->objWork, 32, 0, 0, 0, 0);

    SetTaskState(&work->objWork, DecorationSys__State_TripleGrindRailLeaf_Active);
}

void DecorationSys__State_TripleGrindRailLeaf_Active(StageDecoration *work)
{
    if (mtMathRandRepeat(32) == 0)
        work->objWork.velocity.x = -work->objWork.velocity.x;

    if (mtMathRandRepeat(32) == 0)
        work->objWork.velocity.y >>= 2;
}

StageDecoration *DecorationSys__CreateSurfaceDebris(MapDecor *mapDecor, fx32 x, fx32 y, s32 type)
{
    StageDecoration *work = DecorationSys__Construct(sizeof(StageDecoration), mapDecor, x, y, FALSE);

    work->objWork.moveFlag |= STAGE_TASK_MOVE_FLAG_DISABLE_MOVE_EVENT | STAGE_TASK_MOVE_FLAG_DISABLE_COLLIDE_EVENT;
    work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_DRAW;
    SetTaskState(&work->objWork, DecorationSys__State_SurfaceDebris_Active);

    work->rect[0].parent   = &work->objWork;
    work->rect[0].onDefend = DecorationSys__OnDefend_SurfaceDebris;
    work->rect[0].flag |= OBS_RECT_WORK_FLAG_DISABLE_DEF_RESPONSE | OBS_RECT_WORK_FLAG_DISABLE_ATK_RESPONSE | OBS_RECT_WORK_FLAG_ENABLED;

    switch (mapDecor->id)
    {
        case MAPDECOR_276:
            ObjRect__SetBox2D(&work->rect[0].rect, -32, -32, 32, 32);
            break;

        case MAPDECOR_281:
        case MAPDECOR_282:
            ObjRect__SetBox2D(&work->rect[0].rect, -32, -16, 32, 16);
            break;
    }

    return work;
}

void DecorationSys__State_SurfaceDebris_Active(StageDecoration *work)
{
    if ((work->objWork.flag & STAGE_TASK_FLAG_NO_OBJ_COLLISION) != 0)
    {
        work->objWork.userTimer--;
        if (work->objWork.userTimer <= 0)
            work->objWork.flag &= ~STAGE_TASK_FLAG_NO_OBJ_COLLISION;
    }
}

void DecorationSys__OnDefend_SurfaceDebris(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2)
{
    static u8 animTable[] = { 0, 1, 4, 5 };

    StageDecoration *decor = (StageDecoration *)rect2->parent;
    Player *player         = (Player *)rect1->parent;

    if (decor == NULL || player == NULL)
        return;

    if (player->objWork.objType != STAGE_OBJ_TYPE_PLAYER)
        return;

    switch (decor->mapDecor->id)
    {
        case MAPDECOR_276: // LeafSurfaceDebris (Low Priority)
            if ((player->objWork.moveFlag & STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR) != 0)
            {
                if (MATH_ABS(player->objWork.move.x) + MATH_ABS(player->objWork.move.y) > FLOAT_TO_FX32(1.0))
                {
                    decor->objWork.userTimer = 32;

                    if (mtMathRandRepeat(2) != 0)
                    {
                        fx32 moveX;
                        fx32 moveY;
                        fx32 leafX;
                        fx32 leafY;
                        s32 count;

                        count = 3 + (mtMathRand() & 1);

                        moveX = player->objWork.move.x >> 1;
                        moveY = player->objWork.move.y >> 1;
                        leafX = player->objWork.position.x - moveX * (count >> 1);
                        leafY = player->objWork.position.y - moveY * (count >> 1);

                        fx32 velY = 0;
                        for (s32 i = 0; i < count; i++)
                        {
                            DecorationSys__CreateTripleGrindRailLeaf(leafX + mtMathRandRange(-FLOAT_TO_FX32(8.0), FLOAT_TO_FX32(8.0)),
                                                                     leafY + mtMathRandRange(-FLOAT_TO_FX32(4.0), FLOAT_TO_FX32(4.0)),
                                                                     mtMathRandRange(-FLOAT_TO_FX32(2.0), FLOAT_TO_FX32(2.0)),
                                                                     mtMathRandRange(-FLOAT_TO_FX32(1.0), FLOAT_TO_FX32(1.0)) + (velY + (i * -FLOAT_TO_FX32(0.25))), animTable[i]);

                            leafX += moveX;
                            leafY += moveY;
                        }
                    }
                }
            }
            break;

        case MAPDECOR_281: // WaterSurfaceDebris (High Priority)
        case MAPDECOR_282: // WaterSurfaceDebris (Low Priority)
            if ((player->objWork.moveFlag & (STAGE_TASK_MOVE_FLAG_PREV_TOUCHING_FLOOR | STAGE_TASK_MOVE_FLAG_TOUCHING_FLOOR)) != 0)
            {
                if (MATH_ABS(player->objWork.move.x) > FLOAT_TO_FX32(0.5) || player->objWork.move.y)
                {
                    decor->objWork.userTimer = 4;

                    EffectWaterWake *effect = CreateEffectWaterWakeForPlayer2(player);
                    if (decor->mapDecor->id == MAPDECOR_281)
                        StageTask__SetAnimatorPriority(&effect->objWork, SPRITE_PRIORITY_1);
                }
            }
            break;
    }

    decor->objWork.flag |= STAGE_TASK_FLAG_NO_OBJ_COLLISION;
}

s32 DecorationSys__CreateChildAnimator(s32 childType)
{
    s32 nextSlot = -1;
    s32 lastSlot = -1;

    s32 i = 0;
    for (; i < (s32)ARRAY_COUNT(sDecorAnimatorList); i++)
    {
        if (sDecorAnimatorList[i].childCount != 0)
        {
            if (childType != sDecorAnimatorList[i].childType)
                continue;

            nextSlot = i;
            break;
        }

        lastSlot = i;
    }

    if (nextSlot == -1)
    {
        if (lastSlot == -1)
            return 0;

        StageDecoration *decor                                            = DecorationSys__CreateTempDecoration(childType, 0, 0);
        sDecorAnimatorList[lastSlot].childAnimator                        = decor;
        sDecorAnimatorList[decor->objWork.userTimer = lastSlot].childType = childType;

        nextSlot = lastSlot;
    }

    sDecorAnimatorList[nextSlot].childCount++;
    return nextSlot;
}

void DecorationSys__DestroyChildAnimator(s32 id)
{
    if (sDecorAnimatorList[id].childCount != 0)
    {
        sDecorAnimatorList[id].childCount--;
        if (sDecorAnimatorList[id].childCount == 0)
        {
            QueueDestroyStageTask(&sDecorAnimatorList[id].childAnimator->objWork);
            sDecorAnimatorList[id].childAnimator = NULL;
            sDecorAnimatorList[id].childType     = MAPDECOR_0;
        }
    }
}

void DecorationSys__InitCmn_AnimatedInstance(StageDecoration *work)
{
    SetDecorOutFunc(&work->objWork, DecorationSys__Draw_AnimatedInstance);
    work->objWork.flag |= STAGE_TASK_FLAG_DISABLE_VIEWCHECK_EVENT;
    work->destructor = DecorationSys__Destructor_AnimatedInstance;
    AnimatorSpriteDS__ProcessAnimationFast(&work->objWork.obj_2d->ani);
}

void DecorationSys__Destructor_AnimatedInstance(StageDecoration *work)
{
    s32 slot = work->objWork.userTimer;
    if (sDecorAnimatorList[slot].childAnimator == work)
    {
        sDecorAnimatorList[slot].childAnimator = NULL;
        sDecorAnimatorList[slot].childCount    = 0;
        sDecorAnimatorList[slot].childType     = MAPDECOR_0;
    }

    DecorationSys__Destructor_Common(work);
}

void DecorationSys__Draw_AnimatedInstance(StageDecoration *work)
{
    AnimatorSpriteDS__ProcessAnimationFast(&work->objWork.obj_2d->ani);
}

void DecorationSys__InitCmn_AnimatedGlobal(StageDecoration *work)
{
    u16 childType = 0xFFFF;
    switch (work->mapDecor->id)
    {
        case MAPDECOR_271:
            childType = MAPDECOR_298;
            break;

        case MAPDECOR_254:
            childType = MAPDECOR_299;
            break;

        case MAPDECOR_64:
            childType = MAPDECOR_300;
            break;

        case MAPDECOR_277:
            childType = MAPDECOR_301;
            break;

        case MAPDECOR_278:
            childType = MAPDECOR_302;
            break;

        case MAPDECOR_279:
            childType = MAPDECOR_303;
            break;

        case MAPDECOR_280:
            childType = MAPDECOR_304;
            break;
    }

    if (childType != 0xFFFF)
    {
        s32 slot = DecorationSys__CreateChildAnimator(childType);
        if (slot != -1)
        {
            StageDecoration *childAnimator = sDecorAnimatorList[slot].childAnimator;

            work->objWork.userTimer = slot;
            work->objWork.obj_2d    = childAnimator->objWork.obj_2d;
            work->objWork.displayFlag |= DISPLAY_FLAG_DISABLE_UPDATE;
            work->destructor = DecorationSys__Destructor_AnimatedGlobal;
        }
    }
}

void DecorationSys__Destructor_AnimatedGlobal(StageDecoration *work)
{
    work->objWork.obj_2d = NULL;

    DecorationSys__DestroyChildAnimator(work->objWork.userTimer);
    DecorationSys__Destructor_Common(work);
}

void DecorationSys__SetAnimation(StageDecoration *work, u16 anim)
{
    AnimatorSpriteDS__SetAnimation(&work->objWork.obj_2d->ani, anim);

    for (s32 c = 0; c < STAGETASK_COLLIDER_COUNT; c++)
    {
        if (work->objWork.colliderList[c] != NULL && work->objWork.colliderFlags[c] != STAGE_TASK_COLLIDER_FLAGS_NONE)
            work->objWork.colliderList[c]->flag &= ~OBS_RECT_WORK_FLAG_ENABLED;
    }
}