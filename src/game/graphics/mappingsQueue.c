#include <game/graphics/mappingsQueue.h>
#include <game/system/allocator.h>
#include <game/graphics/renderCore.h>
#include <game/graphics/vramSystem.h>

// --------------------
// STRUCTS
// --------------------

typedef struct MappingsQueueEntry_
{
    struct MappingsQueueEntry_ *next;
    u16 type;
    u16 dstMappingsStride;
    u32 dstMappingsOffset;
    u8 *dstMappingsPtr;
    u16 displayWidth;
    u16 displayHeight;
    u8 *srcMappingsPtr;
    u32 srcMappingsStride;
    u32 srcMappingsOffset;
} MappingsQueueEntry;

// --------------------
// TYPES
// --------------------

typedef void (*MappingsQueueReadFunc)(MappingsQueueEntry *entry);

// --------------------
// FUNCTION DECLS
// --------------------

struct MappingsQueueInfo
{
    u32 vramLocation[2];
    u8 bgTileDimensions[24][2];
    u8 bgTileSize[24];
};

static MappingsQueueEntry *Mappings__AddToList(void);
static void Mappings__ReadMappingsFunc1(MappingsQueueEntry *entry);
static void Mappings__ReadMappingsFunc2(MappingsQueueEntry *entry);

// --------------------
// VARIABLES
// --------------------

static MappingsQueueEntry *sMappingsListStart;
static MappingsQueueEntry *sMappingsListEnd;

static const MappingsQueueReadFunc sReadTable[] = { Mappings__ReadMappingsFunc1, Mappings__ReadMappingsFunc2 };

static const struct MappingsQueueInfo sMappingsQueueSystem = {
    .vramLocation = {
        HW_BG_VRAM, HW_DB_BG_VRAM
    },

    .bgTileDimensions = {
        [MAPPINGS_MODE_TEXT_256x256_A]  		= { 0x20, 0x20 }, 
		[MAPPINGS_MODE_TEXT_512x256_A]  		= { 0x40, 0x20 }, 
		[MAPPINGS_MODE_TEXT_256x512_A]  		= { 0x20, 0x40 }, 
		[MAPPINGS_MODE_TEXT_512x512_A]  		= { 0x40, 0x40 }, 
		[MAPPINGS_MODE_AFFINE_128x128_A]  		= { 0x10, 0x10 }, 
		[MAPPINGS_MODE_AFFINE_256x256_A]  		= { 0x20, 0x20 }, 
		[MAPPINGS_MODE_AFFINE_512x512_A]  		= { 0x40, 0x40 }, 
		[MAPPINGS_MODE_AFFINE_1024x1024_A]  	= { 0x80, 0x80 }, 
		[MAPPINGS_MODE_256x16PLTT_128x128_A]  	= { 0x10, 0x10 },
	    [MAPPINGS_MODE_256x16PLTT_256x256_A]  	= { 0x20, 0x20 }, 
		[MAPPINGS_MODE_256x16PLTT_512x512_A]  	= { 0x40, 0x40 }, 
		[MAPPINGS_MODE_256x16PLTT_1024x1024_A]  = { 0x80, 0x80 }, 
		[MAPPINGS_MODE_TEXT_256x256_B]  		= { 0x20, 0x20 }, 
		[MAPPINGS_MODE_TEXT_512x256_B]  		= { 0x40, 0x20 }, 
		[MAPPINGS_MODE_TEXT_256x512_B]  		= { 0x20, 0x40 }, 
		[MAPPINGS_MODE_TEXT_512x512_B]  		= { 0x40, 0x40 }, 
		[MAPPINGS_MODE_AFFINE_128x128_B] 		= { 0x10, 0x10 }, 
		[MAPPINGS_MODE_AFFINE_256x256_B] 		= { 0x20, 0x20 },
	    [MAPPINGS_MODE_AFFINE_512x512_B] 		= { 0x40, 0x40 }, 
		[MAPPINGS_MODE_AFFINE_1024x1024_B] 		= { 0x80, 0x80 }, 
		[MAPPINGS_MODE_256x16PLTT_128x128_B] 	= { 0x10, 0x10 }, 
		[MAPPINGS_MODE_256x16PLTT_256x256_B] 	= { 0x20, 0x20 }, 
		[MAPPINGS_MODE_256x16PLTT_512x512_B] 	= { 0x40, 0x40 }, 
		[MAPPINGS_MODE_256x16PLTT_1024x1024_B] 	= { 0x80, 0x80 },
    },

    .bgTileSize = {
        [MAPPINGS_MODE_TEXT_256x256_A]  		= sizeof(GXScrFmtText), 
		[MAPPINGS_MODE_TEXT_512x256_A]  		= sizeof(GXScrFmtText), 
		[MAPPINGS_MODE_TEXT_256x512_A]  		= sizeof(GXScrFmtText), 
		[MAPPINGS_MODE_TEXT_512x512_A]  		= sizeof(GXScrFmtText), 
		[MAPPINGS_MODE_AFFINE_128x128_A]  		= sizeof(GXScrFmtAffine), 
		[MAPPINGS_MODE_AFFINE_256x256_A]  		= sizeof(GXScrFmtAffine), 
		[MAPPINGS_MODE_AFFINE_512x512_A]  		= sizeof(GXScrFmtAffine), 
		[MAPPINGS_MODE_AFFINE_1024x1024_A]  	= sizeof(GXScrFmtAffine), 
		[MAPPINGS_MODE_256x16PLTT_128x128_A]  	= sizeof(GXScrFmtText), 
		[MAPPINGS_MODE_256x16PLTT_256x256_A]  	= sizeof(GXScrFmtText), 
		[MAPPINGS_MODE_256x16PLTT_512x512_A]  	= sizeof(GXScrFmtText), 
		[MAPPINGS_MODE_256x16PLTT_1024x1024_A]	= sizeof(GXScrFmtText), 
		[MAPPINGS_MODE_TEXT_256x256_B]  		= sizeof(GXScrFmtText), 
		[MAPPINGS_MODE_TEXT_512x256_B]  		= sizeof(GXScrFmtText), 
		[MAPPINGS_MODE_TEXT_256x512_B]  		= sizeof(GXScrFmtText), 
		[MAPPINGS_MODE_TEXT_512x512_B]  		= sizeof(GXScrFmtText), 
		[MAPPINGS_MODE_AFFINE_128x128_B] 		= sizeof(GXScrFmtAffine), 
		[MAPPINGS_MODE_AFFINE_256x256_B] 		= sizeof(GXScrFmtAffine), 
		[MAPPINGS_MODE_AFFINE_512x512_B] 		= sizeof(GXScrFmtAffine), 
		[MAPPINGS_MODE_AFFINE_1024x1024_B] 		= sizeof(GXScrFmtAffine), 
		[MAPPINGS_MODE_256x16PLTT_128x128_B] 	= sizeof(GXScrFmtText), 
		[MAPPINGS_MODE_256x16PLTT_256x256_B] 	= sizeof(GXScrFmtText), 
		[MAPPINGS_MODE_256x16PLTT_512x512_B] 	= sizeof(GXScrFmtText), 
		[MAPPINGS_MODE_256x16PLTT_1024x1024_B] 	= sizeof(GXScrFmtText)
    },
};

// --------------------
// INLINE FUNCTIONS
// --------------------

#ifdef NON_MATCHING
// The tiles of a text background's screen, to a side
#define BG_SCREEN_SIZE 32

// Where each screen of a text background of 512 x 512 pixels starts, in tiles
#define BG_SCREEN_TOP_LEFT     (0 * BG_SCREEN_SIZE * BG_SCREEN_SIZE)
#define BG_SCREEN_TOP_RIGHT    (1 * BG_SCREEN_SIZE * BG_SCREEN_SIZE)
#define BG_SCREEN_BOTTOM_LEFT  (2 * BG_SCREEN_SIZE * BG_SCREEN_SIZE)
#define BG_SCREEN_BOTTOM_RIGHT (3 * BG_SCREEN_SIZE * BG_SCREEN_SIZE)

RUSH_INLINE u16 LimitToScreen(u16 offset, u16 size)
{
    return offset + size > BG_SCREEN_SIZE ? BG_SCREEN_SIZE - offset : size;
}

// Every measure is in tiles.
RUSH_INLINE void SetQueueEntry(MappingsQueueEntry *entry, u8 *dst, u32 dstWidth, u32 dstOffset, void *src, u32 srcWidth, u32 srcOffset, u16 width, u16 height, u32 tileSize)
{
    entry->type              = 0;
    entry->dstMappingsStride = tileSize * dstWidth;
    entry->dstMappingsOffset = tileSize * dstOffset;
    entry->dstMappingsPtr    = dst;
    entry->srcMappingsPtr    = src;
    entry->srcMappingsStride = tileSize * srcWidth;
    entry->srcMappingsOffset = tileSize * srcOffset;
    entry->displayWidth      = tileSize * width;
    entry->displayHeight     = height;
}

RUSH_INLINE void SetScreenEntry(MappingsQueueEntry *entry, u8 *dst, u32 screen, u16 dstX, u16 dstY, void *src, s32 srcWidth, s32 srcX, s32 srcY, u16 width, u16 height)
{
    SetQueueEntry(entry, dst, BG_SCREEN_SIZE, screen + dstX + BG_SCREEN_SIZE * dstY, src, srcWidth, srcX + srcWidth * srcY, width, height, sizeof(GXScrFmtText));
}

RUSH_INLINE void CopyMappingsRows(MappingsQueueEntry *entry, u8 *src)
{
    u8 *dst       = &entry->dstMappingsPtr[entry->dstMappingsOffset];
    u16 rows      = entry->displayHeight;
    u16 size      = entry->displayWidth;
    u32 srcStride = entry->srcMappingsStride;
    u16 dstStride = entry->dstMappingsStride;

    while (rows-- != 0)
    {
        RenderCore_DMACopy(src, dst, size);
        src += srcStride;
        dst += dstStride;
    }
}
#endif

// --------------------
// FUNCTIONS
// --------------------

void InitMappingsQueueSystem(void)
{
    sMappingsListStart = NULL;
    sMappingsListEnd   = NULL;
}

void Mappings__ReadList(void)
{
    MappingsQueueEntry *entry = sMappingsListStart;
    while (entry)
    {
        sReadTable[entry->type](entry);
        FreeQueueEntry((QueueEntry *)sMappingsListStart);

        entry             = sMappingsListStart->next;
        sMappingsListStart = entry;
        if (sMappingsListStart == NULL)
            sMappingsListEnd = NULL;
    }
}

NONMATCH_FUNC void Mappings__ReadMappingsCompressed(void *srcMappingsPtr, fx32 x, fx32 y, s32 width, s32 flag, MappingsMode mode, u16 screenBaseA, u16 screenBaseBlock, u16 offsetX,
                                                    u16 offsetY, u16 displayWidth, u16 displayHeight)
{
    // https://decomp.me/scratch/lQAQP -> 71.20%
#ifdef NON_MATCHING
    u32 vramLocation[] = { sMappingsQueueSystem.vramLocation[0], sMappingsQueueSystem.vramLocation[1] };
    MappingsQueueEntry *entry;

    BOOL useEngineB = !((s32)mode >= MAPPINGS_MODE_TEXT_256x256_A && (s32)mode < MAPPINGS_MODE_TEXT_256x256_B);
    s32 tileSize    = sMappingsQueueSystem.bgTileSize[mode];
    u8 *dst         = (u8 *)vramLocation[useEngineB] + 0x10000 * screenBaseA + 0x800 * screenBaseBlock;

    if (flag == 0)
    {
        // A text background of more than 256 pixels is in several screens of 32 x 32 tiles
        switch ((s32)mode)
        {
            case MAPPINGS_MODE_TEXT_512x512_A:
            case MAPPINGS_MODE_TEXT_512x512_B:
                if (offsetX < BG_SCREEN_SIZE && offsetY + displayHeight > BG_SCREEN_SIZE)
                {
                    entry = Mappings__AddToList();
                    if (HeapNull == entry)
                        return;

                    s32 srcY;
                    u16 dstY, height;
                    if (offsetY > BG_SCREEN_SIZE)
                    {
                        // An error of the original's: the screens above aren't taken from the line, so it goes past this one.
                        srcY   = y;
                        dstY   = offsetY;
                        height = displayHeight;
                    }
                    else
                    {
                        s32 above = BG_SCREEN_SIZE - offsetY;
                        srcY      = (u16)(y + above);
                        dstY      = 0;
                        height    = displayHeight - above;
                    }

                    SetScreenEntry(entry, dst, BG_SCREEN_BOTTOM_LEFT, offsetX, dstY, srcMappingsPtr, width, x, srcY, LimitToScreen(offsetX, displayWidth), height);
                }

                if (offsetX + displayWidth > BG_SCREEN_SIZE && offsetY + displayHeight > BG_SCREEN_SIZE)
                {
                    entry = Mappings__AddToList();
                    if (HeapNull == entry)
                        return;

                    s32 srcX, srcY;
                    u16 dstX, dstY, columns, height;
                    if (offsetX > BG_SCREEN_SIZE)
                    {
                        srcX    = x;
                        dstX    = offsetX - BG_SCREEN_SIZE;
                        columns = displayWidth;
                    }
                    else
                    {
                        s32 before = BG_SCREEN_SIZE - offsetX;
                        srcX       = (u16)(x + before);
                        dstX       = 0;
                        columns    = displayWidth - before;
                    }

                    if (offsetY > BG_SCREEN_SIZE)
                    {
                        srcY   = y; // the same error
                        dstY   = offsetY;
                        height = displayHeight;
                    }
                    else
                    {
                        s32 above = BG_SCREEN_SIZE - offsetY;
                        srcY      = (u16)(y + above);
                        dstY      = 0;
                        height    = displayHeight - above;
                    }

                    SetScreenEntry(entry, dst, BG_SCREEN_BOTTOM_RIGHT, dstX, dstY, srcMappingsPtr, width, srcX, srcY, columns, height);
                }
                // fallthrough

            case MAPPINGS_MODE_TEXT_512x256_A:
            case MAPPINGS_MODE_TEXT_512x256_B:
                if (offsetX < BG_SCREEN_SIZE && offsetY < BG_SCREEN_SIZE)
                {
                    entry = Mappings__AddToList();
                    if (HeapNull == entry)
                        return;

                    SetScreenEntry(entry, dst, BG_SCREEN_TOP_LEFT, offsetX, offsetY, srcMappingsPtr, width, x, y, LimitToScreen(offsetX, displayWidth),
                                   LimitToScreen(offsetY, displayHeight));
                }

                if (offsetX + displayWidth > BG_SCREEN_SIZE && offsetY < BG_SCREEN_SIZE)
                {
                    entry = Mappings__AddToList();
                    if (HeapNull == entry)
                        return;

                    if (offsetX > BG_SCREEN_SIZE)
                    {
                        offsetX -= BG_SCREEN_SIZE;
                    }
                    else
                    {
                        s32 before = BG_SCREEN_SIZE - offsetX;
                        x          = (u16)(x + before);
                        displayWidth -= before;
                        offsetX = 0;
                    }

                    SetScreenEntry(entry, dst, BG_SCREEN_TOP_RIGHT, offsetX, offsetY, srcMappingsPtr, width, x, y, displayWidth, LimitToScreen(offsetY, displayHeight));
                }
                return;
        }
    }

    entry = Mappings__AddToList();
    if (HeapNull == entry)
        return;

    s32 bgWidth = sMappingsQueueSystem.bgTileDimensions[mode][0];
    SetQueueEntry(entry, dst, bgWidth, offsetX + offsetY * bgWidth, srcMappingsPtr, width, x + width * y, displayWidth, displayHeight, tileSize);
#else
    // clang-format off
    stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, lr}
	sub sp, sp, #0x18
	ldr r4, =0x021120CC // _021120CC
	ldr r9, [sp, #0x44]
	ldr r5, [r4, #0x10]
	ldr r4, [r4, #0x14]
	str r0, [sp]
	str r2, [sp, #4]
	ldr r0, [sp, #0x48]
	mov r11, r1
	str r0, [sp, #0x48]
	ldr r0, [sp, #0x4c]
	mov r10, r3
	str r0, [sp, #0x4c]
	str r5, [sp, #0x10]
	str r4, [sp, #0x14]
	cmp r9, #0
	ldr r8, [sp, #0x50]
	ldr r7, [sp, #0x54]
	ldr r6, [sp, #0x58]
	ldr r5, [sp, #0x5c]
	blt _0207C604
	cmp r9, #0xc
	movlt r0, #0
	strlt r0, [sp, #8]
	blt _0207C60C
_0207C604:
	mov r0, #1
	str r0, [sp, #8]
_0207C60C:
	ldr r0, [sp, #0x40]
	ldr r1, =sMappingsQueueSystem.bgTileSize
	cmp r0, #0
	ldrb r0, [r1, r9]
	str r0, [sp, #0xc]
	bne _0207CA20
	cmp r9, #0xd
	bgt _0207C650
	bge _0207C860
	cmp r9, #3
	bgt _0207CA20
	cmp r9, #1
	blt _0207CA20
	beq _0207C860
	cmp r9, #3
	beq _0207C658
	b _0207CA20
_0207C650:
	cmp r9, #0xf
	bne _0207CA20
_0207C658:
	cmp r8, #0x20
	bhs _0207C748
	add r0, r7, r5
	cmp r0, #0x20
	ble _0207C748
	bl Mappings__AddToList
	mov r4, r0
	mov r0, #0
	bl OS_GetArenaLo
	cmp r0, r4
	addeq sp, sp, #0x18
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	cmp r7, #0x20
	bls _0207C6A0
	ldr r1, [sp, #4]
	mov r2, r7
	mov r0, r5
	b _0207C6C4
_0207C6A0:
	ldr r0, [sp, #4]
	rsb r2, r7, #0x20
	add r0, r0, r2
	mov r0, r0, lsl #0x10
	mov r1, r0, lsr #0x10
	sub r0, r5, r2
	mov r0, r0, lsl #0x10
	mov r0, r0, lsr #0x10
	mov r2, #0
_0207C6C4:
	mla r1, r10, r1, r11
	add r3, r8, r6
	cmp r3, #0x20
	rsbgt r3, r8, #0x20
	add r2, r8, r2, lsl #5
	movle r9, r6
	movgt r3, r3, lsl #0x10
	movgt r9, r3, lsr #0x10
	add r2, r2, #0x800
	mov r3, r2, lsl #1
	mov r2, r1, lsl #1
	mov r1, r9, lsl #1
	mov r9, #0
	strh r9, [r4, #4]
	mov r9, #0x40
	strh r9, [r4, #6]
	str r3, [r4, #8]
	ldr r3, [sp, #0x4c]
	ldr ip, [sp, #8]
	add r9, sp, #0x10
	ldr r9, [r9, ip, lsl #2]
	ldr ip, [sp, #0x48]
	mov r3, r3, lsl #0xb
	add r3, r3, ip, lsl #16
	add r3, r9, r3
	str r3, [r4, #0xc]
	ldr r3, [sp]
	str r3, [r4, #0x14]
	mov r3, r10, lsl #1
	str r3, [r4, #0x18]
	str r2, [r4, #0x1c]
	strh r1, [r4, #0x10]
	strh r0, [r4, #0x12]
_0207C748:
	add r0, r8, r6
	cmp r0, #0x20
	addgt r0, r7, r5
	cmpgt r0, #0x20
	ble _0207C860
	bl Mappings__AddToList
	mov r4, r0
	mov r0, #0
	bl OS_GetArenaLo
	cmp r0, r4
	addeq sp, sp, #0x18
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	cmp r8, #0x20
	bls _0207C798
	sub r0, r8, #0x20
	mov r0, r0, lsl #0x10
	mov r2, r11
	mov r3, r0, lsr #0x10
	mov r1, r6
	b _0207C7B8
_0207C798:
	rsb r1, r8, #0x20
	add r0, r11, r1
	mov r0, r0, lsl #0x10
	mov r2, r0, lsr #0x10
	sub r0, r6, r1
	mov r0, r0, lsl #0x10
	mov r1, r0, lsr #0x10
	mov r3, #0
_0207C7B8:
	cmp r7, #0x20
	bls _0207C7D0
	ldr r9, [sp, #4]
	mov ip, r7
	mov r0, r5
	b _0207C7F4
_0207C7D0:
	ldr r9, [sp, #4]
	rsb r0, r7, #0x20
	add r9, r9, r0
	sub r0, r5, r0
	mov r9, r9, lsl #0x10
	mov r0, r0, lsl #0x10
	mov r9, r9, lsr #0x10
	mov r0, r0, lsr #0x10
	mov ip, #0
_0207C7F4:
	add r3, r3, ip, lsl #5
	mla r2, r10, r9, r2
	mov r9, #0
	add r3, r3, #0xc00
	strh r9, [r4, #4]
	mov r9, #0x40
	strh r9, [r4, #6]
	mov r3, r3, lsl #1
	str r3, [r4, #8]
	ldr r3, [sp, #0x4c]
	ldr ip, [sp, #8]
	add r9, sp, #0x10
	ldr r9, [r9, ip, lsl #2]
	ldr ip, [sp, #0x48]
	mov r3, r3, lsl #0xb
	add r3, r3, ip, lsl #16
	add r3, r9, r3
	str r3, [r4, #0xc]
	ldr r3, [sp]
	mov r2, r2, lsl #1
	str r3, [r4, #0x14]
	mov r3, r10, lsl #1
	str r3, [r4, #0x18]
	mov r1, r1, lsl #1
	str r2, [r4, #0x1c]
	strh r1, [r4, #0x10]
	strh r0, [r4, #0x12]
_0207C860:
	cmp r8, #0x20
	cmplo r7, #0x20
	bhs _0207C924
	bl Mappings__AddToList
	mov r4, r0
	mov r0, #0
	bl OS_GetArenaLo
	cmp r0, r4
	addeq sp, sp, #0x18
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	add r0, r8, r6
	cmp r0, #0x20
	rsbge r0, r8, #0x20
	movlt r2, r6
	movge r0, r0, lsl #0x10
	movge r2, r0, lsr #0x10
	add r0, r7, r5
	cmp r0, #0x20
	rsbgt r0, r7, #0x20
	movle r1, r5
	movgt r0, r0, lsl #0x10
	movgt r1, r0, lsr #0x10
	mov r0, r2, lsl #1
	mov r2, #0
	strh r2, [r4, #4]
	mov r2, #0x40
	strh r2, [r4, #6]
	add r2, r8, r7, lsl #5
	mov r2, r2, lsl #1
	str r2, [r4, #8]
	ldr r2, [sp, #0x4c]
	add r9, sp, #0x10
	mov r3, r2, lsl #0xb
	ldr r2, [sp, #8]
	ldr r9, [r9, r2, lsl #2]
	ldr r2, [sp, #0x48]
	add r2, r3, r2, lsl #16
	add r2, r9, r2
	str r2, [r4, #0xc]
	ldr r2, [sp]
	str r2, [r4, #0x14]
	mov r2, r10, lsl #1
	str r2, [r4, #0x18]
	ldr r2, [sp, #4]
	mla r2, r10, r2, r11
	mov r2, r2, lsl #1
	str r2, [r4, #0x1c]
	strh r0, [r4, #0x10]
	strh r1, [r4, #0x12]
_0207C924:
	add r0, r8, r6
	cmp r0, #0x20
	addle sp, sp, #0x18
	ldmleia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	cmp r7, #0x20
	addhs sp, sp, #0x18
	ldmhsia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	bl Mappings__AddToList
	mov r4, r0
	mov r0, #0
	bl OS_GetArenaLo
	cmp r0, r4
	addeq sp, sp, #0x18
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	cmp r8, #0x20
	bls _0207C974
	sub r0, r8, #0x20
	mov r0, r0, lsl #0x10
	mov r1, r0, lsr #0x10
	b _0207C994
_0207C974:
	rsb r1, r8, #0x20
	add r0, r11, r1
	sub r1, r6, r1
	mov r0, r0, lsl #0x10
	mov r1, r1, lsl #0x10
	mov r11, r0, lsr #0x10
	mov r6, r1, lsr #0x10
	mov r1, #0
_0207C994:
	add r0, r7, r5
	cmp r0, #0x20
	rsbgt r0, r7, #0x20
	movgt r0, r0, lsl #0x10
	movgt r5, r0, lsr #0x10
	add r2, r1, r7, lsl #5
	ldr r0, [sp, #4]
	mov r8, #0
	mla r1, r10, r0, r11
	ldr r0, [sp, #0x4c]
	add r7, r2, #0x400
	mov r2, r0, lsl #0xb
	strh r8, [r4, #4]
	ldr r0, [sp, #8]
	add r3, sp, #0x10
	ldr r3, [r3, r0, lsl #2]
	ldr r0, [sp, #0x48]
	mov r8, #0x40
	add r0, r2, r0, lsl #16
	strh r8, [r4, #6]
	mov r2, r7, lsl #1
	str r2, [r4, #8]
	add r0, r3, r0
	str r0, [r4, #0xc]
	ldr r0, [sp]
	add sp, sp, #0x18
	str r0, [r4, #0x14]
	mov r0, r10, lsl #1
	str r0, [r4, #0x18]
	mov r0, r1, lsl #1
	str r0, [r4, #0x1c]
	mov r0, r6, lsl #1
	strh r0, [r4, #0x10]
	strh r5, [r4, #0x12]
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
_0207CA20:
	bl Mappings__AddToList
	mov r4, r0
	mov r0, #0
	bl OS_GetArenaLo
	cmp r0, r4
	addeq sp, sp, #0x18
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
	ldr r2, =sMappingsQueueSystem.bgTileDimensions
	ldr r1, [sp, #0x4c]
	ldrb r9, [r2, r9, lsl #1]
	mov r3, r1, lsl #0xb
	ldr r2, [sp, #0x48]
	add r1, sp, #0x10
	add r2, r3, r2, lsl #16
	ldr r3, [sp, #8]
	mla r8, r7, r9, r8
	ldr r3, [r1, r3, lsl #2]
	ldr r1, [sp, #0xc]
	ldr r0, [sp, #4]
	mov r7, #0
	mul r9, r1, r9
	strh r7, [r4, #4]
	ldr r1, [sp, #0xc]
	mla r0, r10, r0, r11
	mul r7, r1, r8
	strh r9, [r4, #6]
	ldr r8, [sp, #0xc]
	mul r9, r8, r0
	mov r0, r8
	mul r6, r0, r6
	mul r1, r8, r10
	str r7, [r4, #8]
	add r0, r3, r2
	str r0, [r4, #0xc]
	ldr r0, [sp]
	str r0, [r4, #0x14]
	str r1, [r4, #0x18]
	str r9, [r4, #0x1c]
	strh r6, [r4, #0x10]
	strh r5, [r4, #0x12]
	add sp, sp, #0x18
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, r10, r11, pc}
    // clang-format on
#endif
}

void Mappings__LoadUnknown(void *srcMappingsPtr, fx32 x, fx32 y, s32 width, s32 flag, MappingsMode mode, u16 screenBaseA, u16 screenBaseBlock, u16 offsetX, u16 offsetY,
                           u16 displayWidth, u16 displayHeight)
{
    MappingsQueueEntry *prevStart = sMappingsListStart;
    MappingsQueueEntry *prevEnd   = sMappingsListEnd;

    sMappingsListStart = NULL;
    sMappingsListEnd   = NULL;

    Mappings__ReadMappingsCompressed(srcMappingsPtr, x, y, width, flag, mode, screenBaseA, screenBaseBlock, offsetX, offsetY, displayWidth, displayHeight);
    Mappings__ReadList();

    sMappingsListStart = prevStart;
    sMappingsListEnd   = prevEnd;
}

void Mappings__ReadMappings2(void *mappingsPtr, fx32 x, fx32 y, s32 width, s32 flag, MappingsMode mode, u16 screenBaseA, u16 screenBaseBlock, u16 offsetX, u16 offsetY,
                             u16 displayWidth, u16 displayHeight)
{
    if (MI_GetCompressionType(mappingsPtr) == 0)
    {
        Mappings__ReadMappingsCompressed(mappingsPtr + sizeof(MICompressionHeader), x, y, width, flag, mode, screenBaseA, screenBaseBlock, offsetX, offsetY, displayWidth,
                                         displayHeight);
    }
    else
    {
        s32 tileSize;

        BOOL useEngineB;
        if ((s32)mode >= MAPPINGS_MODE_TEXT_256x256_A && (s32)mode < MAPPINGS_MODE_TEXT_256x256_B)
            useEngineB = FALSE;
        else
            useEngineB = TRUE;

        void *vramLocation[] = { VRAM_BG, VRAM_DB_BG };

        MappingsQueueEntry *entry = Mappings__AddToList();
        tileSize                  = sMappingsQueueSystem.bgTileSize[mode];
        if (HeapNull != entry)
        {
            u8 bgTileWidth           = sMappingsQueueSystem.bgTileDimensions[mode][0];
            entry->type              = 1;
            entry->dstMappingsStride = tileSize * bgTileWidth;
            entry->dstMappingsOffset = tileSize * (offsetX + offsetY * bgTileWidth);
            entry->dstMappingsPtr    = &vramLocation[useEngineB][0x10000 * screenBaseA + 0x800 * screenBaseBlock];
            entry->srcMappingsPtr    = mappingsPtr;
            entry->srcMappingsStride = tileSize * width;
            entry->srcMappingsOffset = tileSize * (x + width * y);
            entry->displayWidth      = tileSize * displayWidth;
            entry->displayHeight     = displayHeight;
        }
    }
}

void Mappings__ReadMappings(void *srcMappingsPtr, fx32 x, fx32 y, s32 width, s32 flag, MappingsMode mode, u16 screenBaseA, u16 screenBaseBlock, u16 offsetX, u16 offsetY,
                            u16 displayWidth, u16 displayHeight)
{
    MappingsQueueEntry *prevStart = sMappingsListStart;
    MappingsQueueEntry *prevEnd   = sMappingsListEnd;

    sMappingsListStart = NULL;
    sMappingsListEnd   = NULL;

    Mappings__ReadMappings2(srcMappingsPtr, x, y, width, flag, mode, screenBaseA, screenBaseBlock, offsetX, offsetY, displayWidth, displayHeight);
    Mappings__ReadList();

    sMappingsListStart = prevStart;
    sMappingsListEnd   = prevEnd;
}

void Mappings__ClearQueue(void)
{
    for (QueueEntry *entry = (QueueEntry *)sMappingsListStart; entry != NULL;)
    {
        FreeQueueEntry(entry);

        entry             = (QueueEntry *)sMappingsListStart->next;
        sMappingsListStart = (MappingsQueueEntry *)entry;
        if (entry == NULL)
            sMappingsListEnd = NULL;
    }
}

static MappingsQueueEntry *Mappings__AddToList(void)
{
    MappingsQueueEntry *entry = (MappingsQueueEntry *)AllocQueueEntry();
    if (entry != HeapNull)
    {
        if (sMappingsListStart == NULL)
            sMappingsListStart = entry;
        else
            sMappingsListEnd->next = entry;

        sMappingsListEnd = entry;
        entry->next     = NULL;
    }
    return entry;
}

NONMATCH_FUNC static void Mappings__ReadMappingsFunc1(MappingsQueueEntry *entry)
{
    // TODO: research this func more
#ifdef NON_MATCHING
    CopyMappingsRows(entry, &entry->srcMappingsPtr[entry->srcMappingsOffset]);
#else
    // clang-format off
    stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	ldrh r6, [r0, #0x12]
	ldr r5, [r0, #0xc]
	ldr r4, [r0, #8]
	sub r1, r6, #1
	mov r1, r1, lsl #0x10
	cmp r6, #0
	add r6, r5, r4
	ldr r3, [r0, #0x14]
	ldr r2, [r0, #0x1c]
	ldrh r8, [r0, #0x10]
	ldrh r9, [r0, #6]
	ldr r5, [r0, #0x18]
	add r4, r3, r2
	mov r7, r1, lsr #0x10
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
_0207CDDC:
	mov r0, r4
	mov r1, r6
	mov r2, r8
	bl RenderCore_DMACopy
	sub r0, r7, #1
	mov r0, r0, lsl #0x10
	cmp r7, #0
	add r4, r4, r5
	add r6, r6, r9
	mov r7, r0, lsr #0x10
	bne _0207CDDC
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
    // clang-format on
#endif
}

NONMATCH_FUNC static void Mappings__ReadMappingsFunc2(MappingsQueueEntry *entry)
{
    // TODO: research this func more
#ifdef NON_MATCHING
    if (MI_GetCompressionType(entry->srcMappingsPtr) != 0)
        RenderCore_CPUCopyCompressed(entry->srcMappingsPtr, &entry->dstMappingsPtr[entry->dstMappingsOffset]);
    else
        CopyMappingsRows(entry, &entry->srcMappingsPtr[entry->srcMappingsOffset + sizeof(MICompressionHeader)]);
#else
    // clang-format off
    stmdb sp!, {r3, r4, r5, r6, r7, r8, r9, lr}
	mov r1, r0
	ldr r0, [r1, #0x14]
	ldr r2, [r0, #0]
	tst r2, #0xf0
	beq _0207CE38
	ldr r2, [r1, #0xc]
	ldr r1, [r1, #8]
	add r1, r2, r1
	bl RenderCore_CPUCopyCompressed
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
_0207CE38:
	ldrh r6, [r1, #0x12]
	ldr r5, [r1, #0xc]
	ldr r4, [r1, #8]
	sub r2, r6, #1
	mov r2, r2, lsl #0x10
	cmp r6, #0
	add r6, r5, r4
	ldr r3, [r1, #0x1c]
	add r0, r0, #4
	ldrh r8, [r1, #0x10]
	ldrh r9, [r1, #6]
	ldr r5, [r1, #0x18]
	add r4, r3, r0
	mov r7, r2, lsr #0x10
	ldmeqia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
_0207CE74:
	mov r0, r4
	mov r1, r6
	mov r2, r8
	bl RenderCore_DMACopy
	sub r0, r7, #1
	mov r0, r0, lsl #0x10
	cmp r7, #0
	add r4, r4, r5
	add r6, r6, r9
	mov r7, r0, lsr #0x10
	bne _0207CE74
	ldmia sp!, {r3, r4, r5, r6, r7, r8, r9, pc}
    // clang-format on
#endif
}