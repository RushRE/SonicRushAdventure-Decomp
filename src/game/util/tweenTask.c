#include <game/util/tweenTask.h>

// --------------------
// FUNCTION DECLS
// --------------------

void TweenTask_Main(void);
void TweenTask_Destructor(Task *task);

// --------------------
// FUNCTIONS
// --------------------

// Starts moving 'value' from 'start' to 'end'. The move takes 'duration' frames, after 'delay' frames of waiting.
NONMATCH_FUNC Task *CreateTweenTask(void *value, u16 valueType, s32 start, s32 end, u16 delay, u16 duration, TweenTaskLerpFunc lerpFunc, fx16 curve, TweenTaskCallback callback, void *arg,
                     u8 pauseLevel, u16 priority, TaskGroup group)
{
#ifdef NON_MATCHING
    Task *task = TaskCreate(TweenTask_Main, TweenTask_Destructor, TASK_FLAG_NONE, pauseLevel, priority, group, TweenTask);

    TweenTask *work = TaskGetWork(task, TweenTask);
    TaskInitWork16(work);

    work->value       = value;
    work->valueType   = valueType;
    work->start       = start;
    work->end         = end;
    work->lerpFunc    = lerpFunc;
    work->delay       = delay;
    work->duration    = duration;
    work->curve       = curve;
    work->callback    = callback;
    work->callbackArg = arg;
    work->speed       = FLOAT_TO_FX32(1.0);

    return task;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, r7, r8, r9, lr}
	sub sp, sp, #0xc
	ldrh r5, [sp, #0x44]
	ldrb r4, [sp, #0x48]
	mov r6, r3
	mov r9, r0
	mov r8, r1
	str r5, [sp]
	mov r7, r2
	ldrb r3, [sp, #0x40]
	ldr r0, =TweenTask_Main
	ldr r1, =TweenTask_Destructor
	str r4, [sp, #4]
	mov r4, #0x28
	mov r2, #0
	str r4, [sp, #8]
	bl TaskCreate_
	mov r5, r0
	bl GetTaskWork_
	mov r4, r0
	mov r0, #0
	mov r1, r4
	mov r2, #0x28
	bl MIi_CpuClear16
	str r9, [r4]
	strh r8, [r4, #0xc]
	str r7, [r4, #4]
	ldr r1, [sp, #0x30]
	str r6, [r4, #8]
	ldrh r0, [sp, #0x28]
	str r1, [r4, #0x18]
	ldrh r1, [sp, #0x2c]
	strh r0, [r4, #0xe]
	ldrsh r0, [sp, #0x34]
	strh r1, [r4, #0x12]
	ldr r1, [sp, #0x38]
	strh r0, [r4, #0x1c]
	ldr r0, [sp, #0x3c]
	str r1, [r4, #0x20]
	str r0, [r4, #0x24]
	mov r1, #0x1000
	mov r0, r5
	strh r1, [r4, #0x14]
	add sp, sp, #0xc
	ldmia sp!, {r4, r5, r6, r7, r8, r9, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void SetTweenTaskCallback(Task *task, TweenTaskCallback callback, void *arg)
{
#ifdef NON_MATCHING
    TweenTask *work = TaskGetWork(task, TweenTask);

    work->callback    = callback;
    work->callbackArg = arg;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r1
	mov r4, r2
	bl GetTaskWork_
	str r5, [r0, #0x20]
	str r4, [r0, #0x24]
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// Callback for whoever keeps a pointer to the task: 'arg' is where, and it is cleared when the task goes.
NONMATCH_FUNC void TweenTaskCallback_ClearTaskPtr(TweenTaskEvent event, TweenTask *work, void *arg)
{
#ifdef NON_MATCHING
    switch (event)
    {
        case TWEENTASK_EVENT_FRAME_START:
        case TWEENTASK_EVENT_VALUE_SET:
        case TWEENTASK_EVENT_FRAME_END:
        case TWEENTASK_EVENT_FINISHED:
        case TWEENTASK_EVENT_DESTROY_SENT:
            break;

        case TWEENTASK_EVENT_DESTROYED:
            if (arg != NULL)
                *(Task **)arg = NULL;
            break;
    }
#else
    // clang-format off
	cmp r0, #5
	addls pc, pc, r0, lsl #2
	bx lr
_0204BF2C:
	bx lr
	bx lr
	bx lr
	bx lr
	b _0204BF44
	bx lr
_0204BF44:
	cmp r2, #0
	movne r0, #0
	strne r0, [r2]
	bx lr
// clang-format on
#endif
}

// The value 'percent' of the way from 'start' to 'end'. For what 'curve' does, see GetTweenPercent.
NONMATCH_FUNC fx32 TweenValue(s32 start, s32 end, s16 percent, s32 curve)
{
#ifdef NON_MATCHING
    fx32 curvedPercent = GetTweenPercent(percent, curve);

    return start + MultiplyFX(end - start, curvedPercent);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r4, r0
	mov r5, r1
	mov r0, r2
	mov r1, r3
	bl GetTweenPercent
	sub r1, r5, r4
	smull r2, r0, r1, r0
	adds r1, r2, #0x800
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	add r0, r4, r1
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void TweenVec2(Vec2Fx32 *result, Vec2Fx32 *start, Vec2Fx32 *end, fx32 percent, fx16 curve)
{
#ifdef NON_MATCHING
    fx32 curvedPercent = GetTweenPercent(percent, curve);

    result->x = start->x + MultiplyFX(end->x - start->x, curvedPercent);
    result->y = start->y + MultiplyFX(end->y - start->y, curvedPercent);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r5, r1
	ldrsh r1, [sp, #0x10]
	mov r6, r0
	mov r4, r2
	mov r0, r3
	bl GetTweenPercent
	ldr ip, [r5]
	ldr r1, [r4, #0]
	sub r1, r1, ip
	smull r3, r2, r1, r0
	adds r3, r3, #0x800
	adc r1, r2, #0
	mov r2, r3, lsr #0xc
	orr r2, r2, r1, lsl #20
	add r1, ip, r2
	str r1, [r6]
	ldr r3, [r5, #4]
	ldr r1, [r4, #4]
	sub r1, r1, r3
	smull r2, r0, r1, r0
	adds r1, r2, #0x800
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	add r0, r3, r1
	str r0, [r6, #4]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void TweenVec3(VecFx32 *result, VecFx32 *start, VecFx32 *end, fx32 percent, fx16 curve)
{
#ifdef NON_MATCHING
    fx32 curvedPercent = GetTweenPercent(percent, curve);

    result->x = start->x + MultiplyFX(end->x - start->x, curvedPercent);
    result->y = start->y + MultiplyFX(end->y - start->y, curvedPercent);
    result->z = start->z + MultiplyFX(end->z - start->z, curvedPercent);
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r5, r1
	ldrsh r1, [sp, #0x10]
	mov r6, r0
	mov r4, r2
	mov r0, r3
	bl GetTweenPercent
	ldr ip, [r5]
	ldr r1, [r4, #0]
	sub r1, r1, ip
	smull r3, r2, r1, r0
	adds r3, r3, #0x800
	adc r1, r2, #0
	mov r2, r3, lsr #0xc
	orr r2, r2, r1, lsl #20
	add r1, ip, r2
	str r1, [r6]
	ldr ip, [r5, #4]
	ldr r1, [r4, #4]
	sub r1, r1, ip
	smull r3, r2, r1, r0
	adds r3, r3, #0x800
	adc r1, r2, #0
	mov r2, r3, lsr #0xc
	orr r2, r2, r1, lsl #20
	add r1, ip, r2
	str r1, [r6, #4]
	ldr r3, [r5, #8]
	ldr r1, [r4, #8]
	sub r1, r1, r3
	smull r2, r0, r1, r0
	adds r1, r2, #0x800
	adc r0, r0, #0
	mov r1, r1, lsr #0xc
	orr r1, r1, r0, lsl #20
	add r0, r3, r1
	str r0, [r6, #8]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// A 32-bit random number, of three 16-bit ones. It is what a score shows while it is being counted.
NONMATCH_FUNC u32 GetRandomDisplayNumber(void)
{
#ifdef NON_MATCHING
    // the order matters: each one follows from the one before
    u32 middle = mtMathRand();
    u32 high   = mtMathRand();
    u32 low    = mtMathRand();

    return ((middle & 0xFFC0) << 4) | ((high & 0xFFF0) << 16) | ((low & 0xFFC0) >> 6);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	ldr ip, =_mt_math_rand
	ldr r3, =0x0000FFC0
	ldr r4, [ip]
	ldr r0, =0x00196225
	ldr r1, =0x3C6EF35F
	add r2, r3, #0x30
	mla lr, r4, r0, r1
	mla r4, lr, r0, r1
	mla r5, r4, r0, r1
	mov r0, lr, lsr #0x10
	mov r0, r0, lsl #0x10
	mov r1, r4, lsr #0x10
	mov r1, r1, lsl #0x10
	mov r4, r5, lsr #0x10
	and lr, r3, r0, lsr #16
	mov r0, r4, lsl #0x10
	and r2, r2, r1, lsr #16
	mov r1, lr, lsl #4
	and r3, r3, r0, lsr #16
	orr r0, r1, r2, lsl #16
	str r5, [ip]
	orr r0, r0, r3, lsr #6
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

// A number that looks random but is always the same for the same seed.
NONMATCH_FUNC s32 HashSeed(u32 seed)
{
#ifdef NON_MATCHING
    // the constants are the ones of two well-known C libraries' rand()
    u32 hash1 = seed * 1103515245 + 12345;
    u32 hash2 = ((seed << 16) | (seed >> 16)) * 214013 + 2531011;

    return hash1 ^ hash2;
#else
    // clang-format off
	ldr r1, =0x41C64E6D
	mov ip, r0, lsl #0x10
	mul r1, r0, r1
	add r1, r1, #0x39
	ldr r2, =0x000343FD
	ldr r3, =0x00269EC3
	orr r0, ip, r0, lsr #16
	mla r2, r0, r2, r3
	add r0, r1, #0x3000
	eor r0, r0, r2
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void TweenTask_Main(void)
{
#ifdef NON_MATCHING
    TweenTask *work = TaskGetWorkCurrent(TweenTask);

    TweenTaskCallback callback = work->callback;
    void *callbackArg          = work->callbackArg;

    if (callback != NULL)
        callback(TWEENTASK_EVENT_FRAME_START, work, callbackArg);

    if (work->duration <= work->timer)
    {
        if (callback != NULL)
            callback(TWEENTASK_EVENT_FINISHED, work, callbackArg);

        DestroyCurrentTask();

        if (callback != NULL)
            callback(TWEENTASK_EVENT_DESTROY_SENT, NULL, callbackArg);

        return;
    }

    if (work->value != NULL && work->lerpFunc != NULL)
    {
        s32 value = work->lerpFunc(work->start, work->end, FX32_FROM_WHOLE(work->timer) / work->duration, work->curve);

        switch (work->valueType)
        {
            case TWEENTASK_VALUE_SHORT:
                *(u16 *)work->value = value;
                break;

            case TWEENTASK_VALUE_LONG:
                *(u32 *)work->value = value;
                break;

            case TWEENTASK_VALUE_BYTE:
                *(u8 *)work->value = value;
                break;
        }
    }

    if (callback != NULL)
        callback(TWEENTASK_EVENT_VALUE_SET, work, callbackArg);

    work->frameCounter += work->speed;
    while (work->frameCounter >= FLOAT_TO_FX32(1.0))
    {
        work->frameCounter -= FLOAT_TO_FX32(1.0);

        if (work->delay != 0)
            work->delay--;
        else
            work->timer++;
    }

    if (callback != NULL)
        callback(TWEENTASK_EVENT_FRAME_END, work, callbackArg);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	bl GetCurrentTaskWork_
	mov r4, r0
	ldr r5, [r4, #0x20]
	ldr r6, [r4, #0x24]
	cmp r5, #0
	beq _0204C168
	mov r1, r4
	mov r2, r6
	mov r0, #0
	blx r5
_0204C168:
	ldrh r2, [r4, #0x10]
	ldrh r1, [r4, #0x12]
	cmp r1, r2
	bhi _0204C1B0
	cmp r5, #0
	beq _0204C190
	mov r1, r4
	mov r2, r6
	mov r0, #3
	blx r5
_0204C190:
	bl DestroyCurrentTask
	cmp r5, #0
	ldmeqia sp!, {r3, r4, r5, r6, r7, pc}
	mov r2, r6
	mov r0, #5
	mov r1, #0
	blx r5
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
_0204C1B0:
	ldr r0, [r4, #0]
	cmp r0, #0
	ldrne r7, [r4, #0x18]
	cmpne r7, #0
	beq _0204C224
	mov r0, r2, lsl #0xc
	bl _s32_div_f
	mov r2, r0, lsl #0x10
	ldrsh r3, [r4, #0x1c]
	mov r2, r2, asr #0x10
	ldmib r4, {r0, r1}
	blx r7
	ldrsh r1, [r4, #0xc]
	cmp r1, #4
	addls pc, pc, r1, lsl #2
	b _0204C224
_0204C1F0:
	b _0204C224
	b _0204C21C
	b _0204C204
	b _0204C224
	b _0204C210
_0204C204:
	ldr r1, [r4, #0]
	strh r0, [r1]
	b _0204C224
_0204C210:
	ldr r1, [r4, #0]
	str r0, [r1]
	b _0204C224
_0204C21C:
	ldr r1, [r4, #0]
	strb r0, [r1]
_0204C224:
	cmp r5, #0
	beq _0204C23C
	mov r1, r4
	mov r2, r6
	mov r0, #1
	blx r5
_0204C23C:
	ldrsh r1, [r4, #0x16]
	ldrsh r0, [r4, #0x14]
	add r0, r1, r0
	strh r0, [r4, #0x16]
	ldrsh r0, [r4, #0x16]
	cmp r0, #0x1000
	blt _0204C28C
_0204C258:
	ldrsh r0, [r4, #0x16]
	sub r0, r0, #0x1000
	strh r0, [r4, #0x16]
	ldrh r0, [r4, #0xe]
	cmp r0, #0
	subne r0, r0, #1
	strneh r0, [r4, #0xe]
	ldreqh r0, [r4, #0x10]
	addeq r0, r0, #1
	streqh r0, [r4, #0x10]
	ldrsh r0, [r4, #0x16]
	cmp r0, #0x1000
	bge _0204C258
_0204C28C:
	cmp r5, #0
	ldmeqia sp!, {r3, r4, r5, r6, r7, pc}
	mov r1, r4
	mov r2, r6
	mov r0, #2
	blx r5
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void TweenTask_Destructor(Task *task)
{
#ifdef NON_MATCHING
    TweenTask *work = TaskGetWork(task, TweenTask);

    if (work->value != NULL)
    {
        // a byte is left with its last value
        if (work->valueType == TWEENTASK_VALUE_SHORT)
            *(u16 *)work->value = work->end;
        else if (work->valueType == TWEENTASK_VALUE_LONG)
            *(u32 *)work->value = work->end;
    }

    if (work->callback != NULL)
        work->callback(TWEENTASK_EVENT_DESTROYED, work, work->callbackArg);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	bl GetTaskWork_
	mov r1, r0
	ldr r2, [r1, #0]
	cmp r2, #0
	beq _0204C2E0
	ldrsh r0, [r1, #0xc]
	cmp r0, #2
	ldreq r0, [r1, #8]
	streqh r0, [r2]
	beq _0204C2E0
	cmp r0, #4
	ldreq r0, [r1, #8]
	streq r0, [r2]
_0204C2E0:
	ldr r3, [r1, #0x20]
	cmp r3, #0
	ldmeqia sp!, {r3, pc}
	ldr r2, [r1, #0x24]
	mov r0, #4
	blx r3
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Bends a percentage: with a 'curve' above 0 the move starts fast and slows down, below 0 it starts slow and
// speeds up, and at 0 it is even. Each whole 1.0 of 'curve' squares the percentage once more.
NONMATCH_FUNC fx32 GetTweenPercent(fx32 percent, s32 curve)
{
#ifdef NON_MATCHING
    BOOL decelerate;
    fx32 curved;

    if (percent <= FLOAT_TO_FX32(0.0) || percent >= FLOAT_TO_FX32(1.0))
        return MTM_MATH_CLIP_3(percent, FLOAT_TO_FX32(0.0), FLOAT_TO_FX32(1.0));

    if (curve > 0)
    {
        percent    = FLOAT_TO_FX32(1.0) - percent;
        decelerate = TRUE;
    }
    else if (curve < 0)
    {
        curve      = (s16)-curve;
        decelerate = FALSE;
    }
    else
    {
        return percent;
    }

    curved = FX32_TO_WHOLE(percent * percent);
    while (curve > FLOAT_TO_FX32(1.0))
    {
        curve   = (s16)(curve - FLOAT_TO_FX32(1.0));
        percent = curved;
        curved  = (s16)FX32_TO_WHOLE(curved * curved);
    }

    percent += MultiplyFX(curved - percent, curve);

    return decelerate ? FLOAT_TO_FX32(1.0) - percent : percent;
#else
    // clang-format off
	cmp r0, #0
	ble _0204C30C
	cmp r0, #0x1000
	blt _0204C324
_0204C30C:
	cmp r0, #0
	movlt r0, #0
	bxlt lr
	cmp r0, #0x1000
	movgt r0, #0x1000
	bx lr
_0204C324:
	cmp r1, #0
	ble _0204C340
	rsb r0, r0, #0x1000
	mul r2, r0, r0
	mov r3, r2, asr #0xc
	mov ip, #1
	b _0204C35C
_0204C340:
	bxge lr
	mul r2, r0, r0
	rsb r1, r1, #0
	mov r1, r1, lsl #0x10
	mov r3, r2, asr #0xc
	mov r1, r1, asr #0x10
	mov ip, #0
_0204C35C:
	cmp r1, #0x1000
	ble _0204C388
_0204C364:
	mul r2, r3, r3
	sub r0, r1, #0x1000
	mov r0, r0, lsl #0x10
	mov r1, r0, asr #0x10
	mov r2, r2, lsl #4
	mov r0, r3
	cmp r1, #0x1000
	mov r3, r2, asr #0x10
	bgt _0204C364
_0204C388:
	sub r2, r3, r0
	smull r3, r1, r2, r1
	cmp ip, #0
	beq _0204C3B4
	adds r2, r3, #0x800
	adc r1, r1, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	add r0, r0, r2
	rsb r0, r0, #0x1000
	bx lr
_0204C3B4:
	adds r2, r3, #0x800
	adc r1, r1, #0
	mov r2, r2, lsr #0xc
	orr r2, r2, r1, lsl #20
	add r0, r0, r2
	bx lr
// clang-format on
#endif
}
