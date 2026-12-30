#ifndef RUSH_TRUCK_H
#define RUSH_TRUCK_H

#include <stage/gameObject.h>
#include <game/graphics/paletteAnimation.h>

// --------------------
// CONSTANTS
// --------------------

#define TRUCK_TRACK_PARTS     8 // parts of the 3D track kept at once
#define TRUCK_TRACK_LANES     3
#define TRUCK_TRACK_COLUMNS   3
#define TRUCK_COLUMN_OBJECTS  3
#define TRUCK_CANDLE_SIDES    2
#define TRUCK_CANDLE_STRETCHES 3
#define TRUCK_CANDLE_ROWS     2
#define TRUCK_CANDLE_COUNT    3

// --------------------
// STRUCTS
// --------------------

typedef struct Truck3DObject_
{
    GameObjectTask gameWork;
    VecFx32 position;
} Truck3DObject;

// The candles along one way out of a track part: two walls of them, three stretches, two rows a stretch.
typedef struct TruckTrackCandles_
{
    VecFx32 position[TRUCK_CANDLE_SIDES][TRUCK_CANDLE_STRETCHES][TRUCK_CANDLE_ROWS][TRUCK_CANDLE_COUNT];
    u16 rowFlags; // bit (stretch * TRUCK_CANDLE_ROWS + row) set when that row is drawn
    u16 unused;
} TruckTrackCandles;

// One part of the 3D track, with up to three ways out (left, middle, right).
typedef struct Truck3DTrack_
{
    u8 objectType[4]; // [0]: shape of the part; [1..3]: what each column of the part holds
    u16 count[3];     // the parameter of each column (ring count, box content...)
    u16 unused;
    Truck3DObject *objectPtr[TRUCK_TRACK_LANES][TRUCK_TRACK_COLUMNS][TRUCK_COLUMN_OBJECTS];
    VecFx32 position[TRUCK_TRACK_LANES]; // where each way out ends
    VecU16 dir[TRUCK_TRACK_LANES];       // heading of each way out
    u8 trackFlags;                       // bit per way out that exists
    s8 entryLane;                        // way out of the previous part that leads here
    s8 exitLane;                         // way out the truck takes, -1 while not chosen
    u8 unused2[3];
    TruckTrackCandles candles[TRUCK_TRACK_LANES];
} Truck3DTrack;

typedef struct Truck_
{
    GameObjectTask gameWork;
    OBS_ACTION3D_NN_WORK aniTruck;
    AnimatorMDL aniTruckTrack[6];
    AnimatorSprite3D aniRing;
    AnimatorSprite3D aniRingSparkle;
    fx32 trackHeight; // y of the 3D track, 0x7FFFFFFF outside the 3D part
    Truck3DTrack trackList[TRUCK_TRACK_PARTS];
    s16 currentTrackSlot;
    s16 nextTrackSlot;
    fx32 speed3D;
    fx32 trackProgress; // distance covered on the current part
    VecFx32 cameraOffset;
    VecU16 targetDir;
    u16 unused;
    VecFx32 trackPosition; // where the current part starts
    VecU16 trackDir;       // heading of the current part
    s16 endTrackSlot;      // part where the 3D track ends, -1 while not known
    VecFx32 cameraPosition;
    GXDLInfo gxInfo;
    void *cmdList;
    AnimatorSprite3D aniCandle1;
    AnimatorSprite3D aniCandle2;
    PaletteAnimator palCandle;
} Truck;

typedef struct TruckBarrier_
{
    GameObjectTask gameWork;
} TruckBarrier;

typedef struct Truck3DTrigger_
{
    GameObjectTask gameWork;
} Truck3DTrigger;

typedef struct Truck3DRing_
{
    Truck3DObject trackWork;
    AnimatorSprite3D aniRing;
} Truck3DRing;

typedef struct Truck3DItemBox_
{
    Truck3DObject trackWork;
    AnimatorSprite3D aniBox;
    AnimatorSprite3D aniIcon;
} Truck3DItemBox;

typedef struct Truck3DBomb_
{
    Truck3DObject trackWork;
    OBS_ACTION3D_BAC_WORK aniBomb;
} Truck3DBomb;

typedef struct Truck3DSpike_
{
    Truck3DObject trackWork;
    OBS_ACTION3D_BAC_WORK aniSpike;
} Truck3DSpike;

typedef struct Truck3DLava_
{
    Truck3DObject trackWork;
    PaletteAnimator aniPalette;
    VRAMPixelKey vramTexture;
    VRAMPaletteKey vramPalette;
    GXDLInfo gxdlInfo;
    void *drawData;
} Truck3DLava;

// --------------------
// FUNCTIONS
// --------------------

Truck *Truck__Create(MapObject *mapObject, fx32 x, fx32 y, fx32 type);
void Truck__Action_PlayerEnter(Player *player, Truck *truck);

TruckBarrier *TruckBarrier__Create(MapObject *mapObject, fx32 x, fx32 y, fx32 type);
void Truck__Action_Enter3D(Truck *work);

Truck3DTrigger *Truck3DTrigger__Create(MapObject *mapObject, fx32 x, fx32 y, fx32 type);
void Truck__Func_216F760(Truck *work, Truck3DTrack *trackPart);
void Truck__Func_216FB6C(Truck3DTrack *trackPart);

Truck3DRing *Truck3DRing__Create(MapObject *mapObject, fx32 x, fx32 y, fx32 type);
void Truck3DRing__Draw_216FD0C(void);
void Truck3DRing__OnDefend_216FDE8(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);

Truck3DItemBox *Truck3DItemBox__Create(MapObject *mapObject, fx32 x, fx32 y, fx32 type);
void Truck3DItemBox__Destructor(Task *task);
void Truck3DItemBox__State_21700D4(Truck3DItemBox *work);
void Truck3DItemBox__Draw(void);
void Truck3DItemBox__OnDefend_21701EC(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);

Truck3DBomb *TruckBomb3D__Create(MapObject *mapObject, fx32 x, fx32 y, fx32 type);
void TruckBomb3D__State_217044C(Truck3DBomb *work);
void TruckBomb3D__OnHit_217050C(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);

Truck3DSpike *TruckSpike3D__Create(MapObject *mapObject, fx32 x, fx32 y, fx32 type);
void TruckSpike3D__State_2170714(Truck3DSpike *work);

Truck3DLava *TruckLava3D__Create(MapObject *mapObject, fx32 x, fx32 y, fx32 type);
void TruckLava3D__Destructor(Task *task);
void TruckLava3D__Draw_2170B24(void);

void Truck__Destructor(Task *task);
void Truck__State_2170D44(Truck *work);
void Truck__State_2170E10(Truck *work);
void Truck__State_2171064(Truck *work);
void Truck__Func_21711D8(Truck *work);
void Truck__State_2171280(Truck *work);
void Truck__OnDefend_21712A4(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void Truck__State_2171368(Truck *work);
void Truck__State_2171724(Truck *work);
void Truck__State_2171F98(Truck *work);
void Truck__Draw_21724F4(void);
void Truck3DTrigger__OnDefend_2173030(OBS_RECT_WORK *rect1, OBS_RECT_WORK *rect2);
void Truck__Func_2173204(Truck *work, MapObject *mapObject);
void Truck__Func_217322C(Truck *work, u8 type, u8 column0, u8 column1, u8 column2);
void Truck__Func_2173304(Truck3DTrack *work, Truck3DTrack *previous);

#endif // RUSH_TRUCK_H
