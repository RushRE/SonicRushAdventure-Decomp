#ifndef RUSH_TWEENTASK_H
#define RUSH_TWEENTASK_H

#include <game/system/task.h>
#include <game/math/mtMath.h>

// --------------------
// ENUMS
// --------------------

// what a TweenTaskCallback is called for
enum TweenTaskEvent_
{
    TWEENTASK_EVENT_FRAME_START,  // a frame starts, the value is the last frame's
    TWEENTASK_EVENT_VALUE_SET,    // the value of this frame was written
    TWEENTASK_EVENT_FRAME_END,    // the time was moved on
    TWEENTASK_EVENT_FINISHED,     // the time is over, the task is about to be destroyed
    TWEENTASK_EVENT_DESTROYED,    // from the destructor, after the end value was written
    TWEENTASK_EVENT_DESTROY_SENT, // the task was asked to destroy itself, there is no work
};
typedef s32 TweenTaskEvent;

// what the value is, by its size
enum TweenTaskValueType_
{
    TWEENTASK_VALUE_NONE  = 0,
    TWEENTASK_VALUE_BYTE  = 1,
    TWEENTASK_VALUE_SHORT = 2,
    TWEENTASK_VALUE_LONG  = 4,
};
typedef s16 TweenTaskValueType;

// --------------------
// TYPES
// --------------------

struct TweenTask_;

typedef void (*TweenTaskCallback)(TweenTaskEvent event, struct TweenTask_ *work, void *arg);
typedef fx32 (*TweenTaskLerpFunc)(s32 start, s32 end, s16 percent, s32 curve);

// --------------------
// STRUCTS
// --------------------

// Moves a value of someone else's from one number to another over some frames
typedef struct TweenTask_
{
    void *value;
    s32 start;
    s32 end;
    TweenTaskValueType valueType;
    u16 delay;
    u16 timer;
    u16 duration;
    fx16 speed;        // frames moved on each frame
    fx16 frameCounter; // the part of a frame that has gone by
    TweenTaskLerpFunc lerpFunc;
    fx16 curve;
    TweenTaskCallback callback;
    void *callbackArg;
} TweenTask;

// --------------------
// FUNCTIONS
// --------------------

Task *CreateTweenTask(void *value, u16 valueType, s32 start, s32 end, u16 delay, u16 duration, TweenTaskLerpFunc lerpFunc, fx16 curve, TweenTaskCallback callback, void *arg,
                     u8 pauseLevel, u16 priority, TaskGroup group);
void SetTweenTaskCallback(Task *task, TweenTaskCallback callback, void *arg);
void TweenTaskCallback_ClearTaskPtr(TweenTaskEvent event, TweenTask *work, void *arg);
fx32 TweenValue(s32 start, s32 end, s16 percent, s32 curve);
void TweenVec2(Vec2Fx32 *result, Vec2Fx32 *start, Vec2Fx32 *end, fx32 percent, fx16 curve);
void TweenVec3(VecFx32 *result, VecFx32 *start, VecFx32 *end, fx32 percent, fx16 curve);
u32 GetRandomDisplayNumber(void);
s32 HashSeed(u32 seed);
fx32 GetTweenPercent(fx32 percent, s32 curve);

#endif // RUSH_TWEENTASK_H
