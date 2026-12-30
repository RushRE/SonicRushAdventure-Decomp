#include <game/save/saveGame.h>
#include <game/save/saveManager.h>
#include <game/system/sysEvent.h>
#include <game/file/cardBackup.h>
#include <game/graphics/renderCore.h>
#include <seaMap/seaMapManager.h>

#ifndef RUSH_CONTEST

// --------------------
// CONSTANTS
// --------------------

#define SAVEGAME_FILE_SIGNATURE "sonic_rush2"

// Blocks are aligned to 0x80 bytes when written to card
#define SAVEGAME_PAGE_SIZE              0x80
#define SAVEGAME_PAGE_PADDING(byteSize) (SAVEGAME_PAGE_SIZE - ((byteSize) % SAVEGAME_PAGE_SIZE))

// Determine block write size
#define SAVEGAME_BLOCK_CARD_SIZE(blockSize) ((2 * (blockSize)) + sizeof(SaveIOBlockHeader))

// Determine Block write size (aligned upwards to 0x80 bytes)
#define SAVEGAME_BLOCK_PADDED_CARD_SIZE(blockSize) (SAVEGAME_BLOCK_CARD_SIZE(blockSize) + SAVEGAME_PAGE_PADDING(SAVEGAME_BLOCK_CARD_SIZE(blockSize)))

// The card has four copies of the save, one after the other past the signature's page, and each block of a copy has its data twice.
#define SAVEGAME_CARD_COPIES  4
#define SAVEGAME_BLOCK_COPIES 2
#define SAVEGAME_ALL_SECTIONS ((1 << SAVEGAME_BLOCK_COPIES) - 1)

// Where the card has a copy of a block
#define SAVEGAME_COPY_CARD_OFFSET(cardOffset, copy) ((cardOffset) + SAVEGAME_FILE_PADDED_CARD_SIZE * (copy) + SAVEGAME_PAGE_SIZE)

// --------------------
// ENUMS
// --------------------

enum SaveBlockState_
{
    SAVE_BLOCK_STATE_OK        = 0,
    SAVE_BLOCK_STATE_CANT_READ = 2, // the card didn't answer
    SAVE_BLOCK_STATE_DAMAGED   = 3, // something had to be left aside, but there is good data
    SAVE_BLOCK_STATE_LOST      = 4, // no data has its checksum
};
typedef u32 SaveBlockState;

// --------------------
// TYPES
// --------------------

typedef void (*SaveGameCallback)(SaveGame *saveGame, SaveBlockFlags blockFlags);
typedef void (*SaveReadGameCallback)(SaveGame *saveGame);

// --------------------
// STRUCTS
// --------------------

typedef struct SaveIOBlockHeader_
{
    u32 checksum;
    u32 writeCount;
} SaveIOBlockHeader;

typedef struct SaveIOBlock_
{
    SaveIOBlockHeader header;
    u8 data[1];
} SaveIOBlock;

// --------------------
// TEMP
// --------------------

#ifdef NON_MATCHING
static const char aSonicRush2[] = SAVEGAME_FILE_SIGNATURE;
#else
NOT_DECOMPILED const char aSonicRush2[];
#endif

// --------------------
// VARIABLES
// --------------------

const SaveGameCallback sSaveWriteCallbackList[1]    = { SaveGame__SaveCallback_OnlineProfile };
const SaveReadGameCallback sSaveReadCallbackList[1] = { SaveGame__LoadCallback_Unknown };
const SaveGameCallback sSaveClearCallbackList[3]    = { SeaMapManager__SaveClearCallback_Chart, SaveGame__ClearCallback_Stage, SaveGame__ClearCallback_Common };

const size_t sSaveGameBlockSizes[9] = {
    // [None] Block Size
    0x00,

    // [System] Block Size
    sizeof(saveGame.system),

    // [Stage] Block Size
    sizeof(saveGame.stage),

    // [Chart] Block Size
    sizeof(saveGame.chart),

    // [Time Attack] Block Size
    sizeof(saveGame.timeAttack),

    // [Viking Cup] Block Size
    sizeof(saveGame.vikingCup),

    // [VS Records] Block Size
    sizeof(saveGame.vsRecords),

    // [Online Profile] Block Size
    sizeof(saveGame.onlineProfile),

    // [Leaderboards] Block Size
    sizeof(saveGame.leaderboards)
};

const size_t sSaveGameBlockCardOffsets[9] = {
    // [None] Block GameCard Offset
    0x00,

    // [System] Block GameCard Offset
    0x00,

    // [Stage] Block GameCard Offset
    SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.system)),

    // [Chart] Block GameCard Offset
    SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.system)) + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.stage)),

    // [Time Attack] Block GameCard Offset
    SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.system)) + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.stage)) + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.chart)),

    // [Viking Cup] Block GameCard Offset
    SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.system)) + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.stage)) + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.chart))
        + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.timeAttack)),

    // [VS Records] Block GameCard Offset
    SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.system)) + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.stage)) + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.chart))
        + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.timeAttack)) + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.vikingCup)),

    // [Online Profile] Block GameCard Offset
    SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.system)) + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.stage)) + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.chart))
        + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.timeAttack)) + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.vikingCup))
        + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.vsRecords)),

    // [Leaderboards] Block GameCard Offset
    SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.system)) + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.stage)) + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.chart))
        + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.timeAttack)) + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.vikingCup))
        + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.vsRecords)) + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.onlineProfile)),
};

// Size of a save file on the GameCard
#define SAVEGAME_FILE_PADDED_CARD_SIZE                                                                                                                                             \
    (SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.system)) + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.stage)) + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.chart))   \
        + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.timeAttack)) + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.vikingCup))                                               \
        + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.vsRecords)) + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.onlineProfile))                                            \
        + SAVEGAME_BLOCK_PADDED_CARD_SIZE(sizeof(saveGame.leaderboards)))

const size_t sSaveGameBlockStructOffsets[9] = {
    // [None] Block Struct Offset
    0x00,

    // [System] Block Struct Offset
    offsetof(SaveGame, system),

    // [Stage] Block Struct Offset
    offsetof(SaveGame, stage),

    // [Chart] Block Struct Offset
    offsetof(SaveGame, chart),

    // [Time Attack] Block Struct Offset
    offsetof(SaveGame, timeAttack),

    // [Viking Cup] Block Struct Offset
    offsetof(SaveGame, vikingCup),

    // [VS Records] Block Struct Offset
    offsetof(SaveGame, vsRecords),

    // [Online Profile] Block Struct Offset
    offsetof(SaveGame, onlineProfile),

    // [Leaderboards] Block Struct Offset
    offsetof(SaveGame, leaderboards)
};

// --------------------
// FUNCTIONS
// --------------------

#include <nitro/code16.h>

// --------------------
// INLINE FUNCTIONS
// --------------------

RUSH_INLINE BOOL CheckBlockValid(size_t cardOffset, SaveIOBlockHeader *blockHeaders)
{
    for (u16 p = 0; p < SAVEGAME_CARD_COPIES; p++)
    {
        if (!ReadFromCardBackup(SAVEGAME_COPY_CARD_OFFSET(cardOffset, p), &blockHeaders[p], sizeof(blockHeaders[p])))
        {
            return FALSE;
        }
    }

    return TRUE;
}

RUSH_INLINE BOOL CanWriteToCard()
{
    char signatureW[sizeof(SAVEGAME_FILE_SIGNATURE)];
    MI_CpuClear16(signatureW, sizeof(SAVEGAME_FILE_SIGNATURE));
    STD_CopyLStringZeroFill(signatureW, aSonicRush2, sizeof(SAVEGAME_FILE_SIGNATURE));

    return WriteToCardBackup(0, signatureW, sizeof(SAVEGAME_FILE_SIGNATURE));
}

#ifdef NON_MATCHING
// The original has all of these expanded in SaveGame__SaveData, SaveGame__LoadData and SaveGame__LoadData2.

// SaveGame__ClearData, expanded.
RUSH_INLINE void ClearSaveBlocks(SaveGame *work, SaveBlockFlags flags)
{
    if ((flags & SAVE_BLOCK_FLAG_ALL) == SAVE_BLOCK_FLAG_ALL)
    {
        MI_CpuClear16(work, sizeof(SaveGame));
    }
    else
    {
        for (s32 b = 0; b < SAVE_BLOCK_COUNT; b++)
        {
            if (((1 << b) & flags) != 0)
                MI_CpuClear16((u8 *)work + sSaveGameBlockStructOffsets[b], sSaveGameBlockSizes[b]);
        }
    }

    for (u32 i = 0; i < ARRAY_COUNT(sSaveClearCallbackList); i++)
    {
        sSaveClearCallbackList[i](work, flags);
    }
}

// Tells if the card has a save of this game.
RUSH_INLINE SaveErrorTypes CheckSaveSignature(void)
{
    SaveErrorTypes error = SAVE_ERROR_NONE;
    char *signature      = HeapAllocHead(HEAP_USER, sizeof(SAVEGAME_FILE_SIGNATURE));

    if (ReadFromCardBackup(0, signature, sizeof(SAVEGAME_FILE_SIGNATURE)))
    {
        if (STD_CompareNString(signature, aSonicRush2, sizeof(SAVEGAME_FILE_SIGNATURE)) != 0)
            error = SAVE_ERROR_INVALID_FORMAT;
    }
    else
    {
        error = SAVE_ERROR_CANT_LOAD;
    }

    HeapFree(HEAP_USER, signature);

    return error;
}

// The checksum of a block: of its write count, then of its data.
RUSH_INLINE u32 GetSaveBlockChecksum(const MATHCRC32Table *crcTable, u32 writeCount, const void *data, size_t size)
{
    MATHCRC32Context context;

    MATH_CRC32Init(&context);
    MATH_CRC32Update(crcTable, &context, &writeCount, sizeof(writeCount));
    MATH_CRC32Update(crcTable, &context, data, size);

    return MATH_CRC32GetHash(&context);
}

// Makes a block as it goes to the card, with its data twice.
RUSH_INLINE SaveIOBlock *CreateSaveBlock(const MATHCRC32Table *crcTable, u32 writeCount, const void *data, size_t size)
{
    size_t cardSize    = SAVEGAME_BLOCK_CARD_SIZE(size);
    SaveIOBlock *block = HeapAllocHead(HEAP_USER, cardSize);
    MI_CpuClear16(block, cardSize);

    block->header.checksum   = GetSaveBlockChecksum(crcTable, writeCount, data, size);
    block->header.writeCount = writeCount;

    for (s32 i = 0; i < SAVEGAME_BLOCK_COPIES; i++)
    {
        MI_CpuCopy16(data, &block->data[size * i], size);
    }

    return block;
}

// Tells which of the two copies of the data in a block have its checksum, a bit for each.
RUSH_INLINE u32 GetValidSections(const MATHCRC32Table *crcTable, SaveIOBlock *block, size_t cardSize)
{
    u32 validSections = 0;
    u32 size          = FX_DivS32(cardSize - sizeof(SaveIOBlockHeader), SAVEGAME_BLOCK_COPIES);

    for (u32 i = 0; i < SAVEGAME_BLOCK_COPIES; i++)
    {
        u32 checksum = block->header.checksum;

        if (checksum == GetSaveBlockChecksum(crcTable, block->header.writeCount, &block->data[size * i], size))
            validSections |= 1 << i;
    }

    return validSections;
}

// Reads a block from the card and checks it.
RUSH_INLINE SaveBlockState ReadSaveBlock(const MATHCRC32Table *crcTable, size_t cardOffset, SaveIOBlock *block, size_t cardSize, u32 *validSections)
{
    *validSections = 0;

    if (!ReadFromCardBackup(cardOffset, block, cardSize))
        return SAVE_BLOCK_STATE_CANT_READ;

    *validSections = GetValidSections(crcTable, block, cardSize);

    if (*validSections == 0)
        return SAVE_BLOCK_STATE_LOST;

    if (*validSections != SAVEGAME_ALL_SECTIONS)
        return SAVE_BLOCK_STATE_DAMAGED;

    return SAVE_BLOCK_STATE_OK;
}

// Sorts the four copies the card has of a block, from the oldest to the newest.
RUSH_INLINE void SortSaveBlocks(SaveIOBlockHeader *blockHeaders, SaveIOBlockHeader **sortedHeaders)
{
    for (u16 c = 0; c < SAVEGAME_CARD_COPIES; c++)
    {
        sortedHeaders[c] = &blockHeaders[c];
    }

    for (u16 i = 0; i < SAVEGAME_CARD_COPIES - 1; i++)
    {
        for (u16 c = 0; c < SAVEGAME_CARD_COPIES - 1; c++)
        {
            SaveIOBlockHeader *header = sortedHeaders[c];
            SaveIOBlockHeader *next   = sortedHeaders[c + 1];

            if (header->writeCount > next->writeCount || (header->writeCount == next->writeCount && header > next))
            {
                sortedHeaders[c]     = next;
                sortedHeaders[c + 1] = header;
            }
        }
    }
}

// Tells which of the copies in the card a header is of.
RUSH_INLINE u16 GetSaveBlockCopy(SaveIOBlockHeader *blockHeaders, SaveIOBlockHeader *header)
{
    u16 copy = 0;
    for (; copy < SAVEGAME_CARD_COPIES; copy++)
    {
        if (&blockHeaders[copy] == header)
            break;
    }

    return copy;
}

// Loads a block from the newest of its copies that has good data. The state is of the copies from that one to the
// oldest: SAVE_BLOCK_STATE_DAMAGED if some of them, or of the newer ones, isn't whole.
RUSH_INLINE SaveBlockState LoadSaveBlock(const MATHCRC32Table *crcTable, size_t cardOffset, void *data, size_t size)
{
    SaveIOBlockHeader blockHeaders[SAVEGAME_CARD_COPIES];
    SaveIOBlockHeader *sortedHeaders[SAVEGAME_CARD_COPIES];
    SaveIOBlock *block   = NULL;
    SaveBlockState state = SAVE_BLOCK_STATE_OK;

    if (!CheckBlockValid(cardOffset, blockHeaders))
    {
        state = SAVE_BLOCK_STATE_CANT_READ;
    }
    else
    {
        SortSaveBlocks(blockHeaders, sortedHeaders);

        size_t cardSize = SAVEGAME_BLOCK_CARD_SIZE(size);
        block           = HeapAllocHead(HEAP_USER, cardSize);

        u32 validSections;
        u16 i = 0;
        for (; i < SAVEGAME_CARD_COPIES; i++)
        {
            u16 copy                 = GetSaveBlockCopy(blockHeaders, sortedHeaders[SAVEGAME_CARD_COPIES - 1 - i]);
            SaveBlockState copyState = ReadSaveBlock(crcTable, SAVEGAME_COPY_CARD_OFFSET(cardOffset, copy), block, cardSize, &validSections);

            if (copyState == SAVE_BLOCK_STATE_OK || copyState == SAVE_BLOCK_STATE_DAMAGED)
            {
                u16 section = 0;
                for (; section < SAVEGAME_BLOCK_COPIES; section++)
                {
                    if (((1 << section) & validSections) != 0)
                        break;
                }

                MI_CpuCopy16(&block->data[section * size], data, size);

                if (copyState == SAVE_BLOCK_STATE_DAMAGED)
                    state = SAVE_BLOCK_STATE_DAMAGED;

                break;
            }

            if (copyState == SAVE_BLOCK_STATE_LOST)
                state = SAVE_BLOCK_STATE_DAMAGED;
        }

        if (i == SAVEGAME_CARD_COPIES)
        {
            state = SAVE_BLOCK_STATE_LOST;
        }
        else
        {
            for (; i < SAVEGAME_CARD_COPIES; i++)
            {
                u16 copy                 = GetSaveBlockCopy(blockHeaders, sortedHeaders[SAVEGAME_CARD_COPIES - 1 - i]);
                SaveBlockState copyState = ReadSaveBlock(crcTable, SAVEGAME_COPY_CARD_OFFSET(cardOffset, copy), block, cardSize, &validSections);

                if (copyState == SAVE_BLOCK_STATE_DAMAGED || copyState == SAVE_BLOCK_STATE_LOST)
                    state = SAVE_BLOCK_STATE_DAMAGED;
            }
        }
    }

    if (block != NULL)
        HeapFree(HEAP_USER, block);

    return state;
}

// Writes the four copies of a block as if it were new. Returns FALSE if one couldn't be written.
RUSH_INLINE BOOL WriteNewSaveBlock(const MATHCRC32Table *crcTable, size_t cardOffset, const void *data, size_t size)
{
    BOOL success       = TRUE;
    SaveIOBlock *block = CreateSaveBlock(crcTable, 0, data, size);

    for (u32 c = 0; c < SAVEGAME_CARD_COPIES; c++)
    {
        if (!WriteToCardBackup(SAVEGAME_COPY_CARD_OFFSET(cardOffset, (u16)c), block, SAVEGAME_BLOCK_CARD_SIZE(size)))
            success = FALSE;
    }

    HeapFree(HEAP_USER, block);

    return success;
}

// Saves a block over the oldest of its copies that is good, or over all of them if none is.
RUSH_INLINE SaveErrorTypes WriteSaveBlock(const MATHCRC32Table *crcTable, size_t cardOffset, const void *data, size_t size)
{
    SaveIOBlockHeader blockHeaders[SAVEGAME_CARD_COPIES];
    SaveIOBlockHeader *sortedHeaders[SAVEGAME_CARD_COPIES];
    SaveBlockState states[SAVEGAME_CARD_COPIES];
    size_t cardSize = SAVEGAME_BLOCK_CARD_SIZE(size);

    if (!CheckBlockValid(cardOffset, blockHeaders))
        return SAVE_ERROR_CANT_LOAD;

    SortSaveBlocks(blockHeaders, sortedHeaders);

    for (u16 c = 0; c < SAVEGAME_CARD_COPIES; c++)
    {
        u32 validSections;
        SaveIOBlock *block = HeapAllocHead(HEAP_USER, cardSize);
        states[c]          = ReadSaveBlock(crcTable, SAVEGAME_COPY_CARD_OFFSET(cardOffset, c), block, cardSize, &validSections);
        HeapFree(HEAP_USER, block);
    }

    for (u16 c = 0; c < SAVEGAME_CARD_COPIES; c++)
    {
        if (states[c] == SAVE_BLOCK_STATE_CANT_READ)
            return SAVE_ERROR_CANT_LOAD;
    }

    // An error of the original's: the states are in the order of the card and the headers from the oldest to the
    // newest, so the state that is looked at isn't always the one of the header the count is taken from.
    u32 writeCount;
    u16 newest = 0;
    for (; newest < SAVEGAME_CARD_COPIES; newest++)
    {
        SaveBlockState state = states[SAVEGAME_CARD_COPIES - 1 - newest];
        if (state == SAVE_BLOCK_STATE_OK || state == SAVE_BLOCK_STATE_DAMAGED)
        {
            writeCount = sortedHeaders[SAVEGAME_CARD_COPIES - 1 - newest]->writeCount;
            break;
        }
    }

    if (newest == SAVEGAME_CARD_COPIES)
        return WriteNewSaveBlock(crcTable, cardOffset, data, size) ? SAVE_ERROR_NONE : SAVE_ERROR_INVALID_FORMAT;

    BOOL success       = FALSE;
    SaveIOBlock *block = CreateSaveBlock(crcTable, writeCount + 1, data, size);

    for (u16 i = 0; i < SAVEGAME_CARD_COPIES; i++)
    {
        u16 copy = GetSaveBlockCopy(blockHeaders, sortedHeaders[i]);

        if (states[copy] == SAVE_BLOCK_STATE_OK || states[copy] == SAVE_BLOCK_STATE_DAMAGED)
        {
            if (WriteToCardBackup(SAVEGAME_COPY_CARD_OFFSET(cardOffset, copy), block, cardSize))
            {
                success = TRUE;
                break;
            }
        }
    }

    HeapFree(HEAP_USER, block);

    return success ? SAVE_ERROR_NONE : SAVE_ERROR_INVALID_FORMAT;
}

// In each copy of a block that has only one of its two sections good, writes it over the other one.
// Returns FALSE if the card can't be read.
RUSH_INLINE BOOL RepairSaveBlock(const MATHCRC32Table *crcTable, size_t cardOffset, size_t size)
{
    for (u16 c = 0; c < SAVEGAME_CARD_COPIES; c++)
    {
        u32 validSections;
        size_t cardSize      = SAVEGAME_BLOCK_CARD_SIZE(size);
        SaveIOBlock *block   = HeapAllocHead(HEAP_USER, cardSize);
        SaveBlockState state = ReadSaveBlock(crcTable, SAVEGAME_COPY_CARD_OFFSET(cardOffset, c), block, cardSize, &validSections);

        if (state == SAVE_BLOCK_STATE_DAMAGED)
        {
            s32 good = 0;
            for (; good < SAVEGAME_BLOCK_COPIES; good++)
            {
                if (((1 << good) & validSections) != 0)
                    break;
            }

            for (s32 i = 0; i < SAVEGAME_BLOCK_COPIES; i++)
            {
                if (((1 << i) & validSections) == 0)
                    MI_CpuCopy16(&block->data[good * size], &block->data[size * i], size);
            }

            // nothing is done if it can't be written
            WriteToCardBackup(SAVEGAME_COPY_CARD_OFFSET(cardOffset, c), block, cardSize);
        }

        if (block != NULL)
            HeapFree(HEAP_USER, block);

        if (state == SAVE_BLOCK_STATE_CANT_READ)
            return FALSE;
    }

    return TRUE;
}

// Writes the copies of a block that were lost.
RUSH_INLINE SaveErrorTypes RestoreSaveBlock(const MATHCRC32Table *crcTable, size_t cardOffset, const void *data, size_t size)
{
    SaveErrorTypes error = SAVE_ERROR_NONE;
    size_t cardSize      = SAVEGAME_BLOCK_CARD_SIZE(size);

    for (u16 c = 0; c < SAVEGAME_CARD_COPIES; c++)
    {
        u32 validSections;
        SaveIOBlock *block   = HeapAllocHead(HEAP_USER, cardSize);
        SaveBlockState state = ReadSaveBlock(crcTable, SAVEGAME_COPY_CARD_OFFSET(cardOffset, c), block, cardSize, &validSections);
        HeapFree(HEAP_USER, block);

        if (state == SAVE_BLOCK_STATE_CANT_READ)
            return SAVE_ERROR_CANT_LOAD;

        if (state == SAVE_BLOCK_STATE_LOST)
        {
            block = CreateSaveBlock(crcTable, 0, data, size);

            // An error of the original's: it is one when the block could be written.
            if (WriteToCardBackup(SAVEGAME_COPY_CARD_OFFSET(cardOffset, c), block, cardSize))
                error = SAVE_ERROR_INVALID_FORMAT;

            HeapFree(HEAP_USER, block);
        }
    }

    return error;
}
#endif

// --------------------
// FUNCTIONS
// --------------------

BOOL SaveGame__InitSaveSize(void)
{
    return InitCardBackupSize();
}

void SaveGame__ClearData(SaveGame *work, SaveBlockFlags flags)
{
    if ((flags & SAVE_BLOCK_FLAG_ALL) == SAVE_BLOCK_FLAG_ALL)
    {
        MI_CpuClear16(work, sizeof(SaveGame));
    }
    else
    {
        for (s32 b = 0; b < SAVE_BLOCK_COUNT; b++)
        {
            if (((1 << b) & flags) != 0)
                MI_CpuClear16((u8 *)work + sSaveGameBlockStructOffsets[b], sSaveGameBlockSizes[b]);
        }
    }

    for (s32 i = 0; i < ARRAY_COUNT(sSaveClearCallbackList); i++)
    {
        sSaveClearCallbackList[i](work, flags);
    }
}

NONMATCH_FUNC SaveErrorTypes SaveGame__SaveData(SaveGame *work, SaveBlockFlags flags)
{
    // https://decomp.me/scratch/biLfi -> 23.57%
#ifdef NON_MATCHING
    SaveErrorTypes error     = SAVE_ERROR_NONE;
    MATHCRC32Table *crcTable = HeapAllocHead(HEAP_USER, sizeof(MATHCRC32Table));
    MATH_CRC32InitTable(crcTable);

    // the first block isn't one: its flag tells to make the whole save anew
    flags &= ~SAVE_BLOCK_FLAG_UNKNOWN;

    switch (CheckSaveSignature())
    {
        case SAVE_ERROR_INVALID_FORMAT:
            flags |= SAVE_BLOCK_FLAG_UNKNOWN;
            break;

        case SAVE_ERROR_CANT_LOAD:
            error = SAVE_ERROR_CANT_LOAD;
            goto END_FUNC;
    }

    if ((flags & SAVE_BLOCK_FLAG_UNKNOWN) != 0 && !CanWriteToCard())
    {
        error = SAVE_ERROR_CANT_LOAD;
        goto END_FUNC;
    }

    for (u32 i = 0; i < ARRAY_COUNT(sSaveWriteCallbackList); i++)
    {
        sSaveWriteCallbackList[i](work, flags);
    }

    if ((flags & SAVE_BLOCK_FLAG_UNKNOWN) != 0)
    {
        BOOL success = TRUE;
        for (s32 b = SAVE_BLOCK_SYSTEM; b < SAVE_BLOCK_COUNT; b++)
        {
            if (!WriteNewSaveBlock(crcTable, sSaveGameBlockCardOffsets[b], (u8 *)work + sSaveGameBlockStructOffsets[b], sSaveGameBlockSizes[b]))
                success = FALSE;
        }

        if (!success)
            error = SAVE_ERROR_INVALID_FORMAT;
    }
    else
    {
        for (s32 b = SAVE_BLOCK_SYSTEM; b < SAVE_BLOCK_COUNT; b++)
        {
            if ((flags & (1 << b)) == 0)
                continue;

            SaveErrorTypes blockError = WriteSaveBlock(crcTable, sSaveGameBlockCardOffsets[b], (u8 *)work + sSaveGameBlockStructOffsets[b], sSaveGameBlockSizes[b]);
            if (blockError != SAVE_ERROR_NONE)
                error = blockError;

            if (blockError == SAVE_ERROR_CANT_LOAD)
                break;
        }
    }

END_FUNC:
    if (crcTable != NULL)
        HeapFree(HEAP_USER, crcTable);

    return error;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0xcc
	str r0, [sp]
	mov r0, #0
	str r0, [sp, #0x18]
	mov r0, #1
	lsl r0, r0, #0xa
	str r1, [sp, #4]
	bl _AllocHeadHEAP_USER
	ldr r1, =0xEDB88320
	str r0, [sp, #0x48]
	bl MATHi_CRC32InitTableRev
	ldr r0, [sp, #4]
	mov r1, #1
	bic r0, r1
	str r0, [sp, #4]
	mov r0, #0xc
	mov r5, #0
	bl _AllocHeadHEAP_USER
	mov r4, r0
	mov r0, r5
	mov r1, r4
	mov r2, #0xc
	bl ReadFromCardBackup
	cmp r0, #0
	beq _0205D978
	ldr r1, =aSonicRush2
	mov r0, r4
	mov r2, #0xc
	bl STD_CompareNString
	cmp r0, #0
	bne _0205D96E
	mov r0, #1
	b _0205D970
_0205D96E:
	mov r0, r5
_0205D970:
	cmp r0, #0
	bne _0205D97A
	mov r5, #1
	b _0205D97A
_0205D978:
	mov r5, #2
_0205D97A:
	mov r0, r4
	bl _FreeHEAP_USER
	cmp r5, #0
	beq _0205D99E
	cmp r5, #1
	beq _0205D98E
	cmp r5, #2
	beq _0205D998
	b _0205D99E
_0205D98E:
	ldr r0, [sp, #4]
	mov r1, #1
	orr r0, r1
	str r0, [sp, #4]
	b _0205D99E
_0205D998:
	mov r0, #2
	str r0, [sp, #0x18]
	b _0205DE5E
_0205D99E:
	ldr r0, [sp, #4]
	mov r1, #1
	mov r5, r0
	and r5, r1
	beq _0205D9D0
	mov r0, #0
	add r1, sp, #0xc0
	mov r2, #0xc
	bl MIi_CpuClear16
	ldr r1, =aSonicRush2
	add r0, sp, #0xc0
	mov r2, #0xc
	bl STD_CopyLStringZeroFill
	mov r0, #0
	add r1, sp, #0xc0
	mov r2, #0xc
	bl WriteToCardBackup
	cmp r0, #0
	bne _0205D9D0
	mov r0, #2
	str r0, [sp, #0x18]
	b _0205DE5E
_0205D9D0:
	mov r4, #0
	ldr r6, =sSaveWriteCallbackList
	b _0205D9E2
_0205D9D6:
	lsl r2, r4, #2
	ldr r0, [sp]
	ldr r1, [sp, #4]
	ldr r2, [r6, r2]
	blx r2
	add r4, r4, #1
_0205D9E2:
	cmp r4, #1
	blo _0205D9D6
	cmp r5, #0
	beq _0205DABC
	mov r0, #1
	str r0, [sp, #0x3c]
	str r0, [sp, #0x40]
_0205D9F0:
	mov r0, #1
	str r0, [sp, #0x44]
	ldr r0, [sp, #0x40]
	ldr r1, =sSaveGameBlockSizes
	lsl r0, r0, #2
	ldr r4, [r1, r0]
	ldr r1, =sSaveGameBlockStructOffsets
	lsl r5, r4, #1
	add r5, #8
	str r0, [sp, #8]
	ldr r7, [r1, r0]
	mov r0, r5
	bl _AllocHeadHEAP_USER
	mov r6, r0
	mov r0, #0
	mov r1, r6
	mov r2, r5
	bl MIi_CpuClear16
	mov r0, #0
	str r0, [sp, #0x78]
	sub r0, r0, #1
	str r0, [sp, #0x7c]
	ldr r0, [sp, #0x48]
	add r1, sp, #0x7c
	add r2, sp, #0x78
	mov r3, #4
	bl MATHi_CRC32UpdateRev
	ldr r2, [sp]
	ldr r0, [sp, #0x48]
	add r1, sp, #0x7c
	add r2, r2, r7
	mov r3, r4
	bl MATHi_CRC32UpdateRev
	ldr r0, [sp, #0x7c]
	mov r5, #0
	mvn r0, r0
	str r0, [r6]
	mov r0, r6
	str r0, [sp, #0x4c]
	add r0, #8
	str r5, [r6, #4]
	str r0, [sp, #0x4c]
_0205DA4C:
	ldr r0, [sp]
	mov r2, r4
	ldr r1, [sp, #0x4c]
	mul r2, r5
	add r1, r1, r2
	add r0, r0, r7
	mov r2, r4
	bl MIi_CpuCopy16
	add r5, r5, #1
	cmp r5, #2
	blt _0205DA4C
	ldr r1, =sSaveGameBlockCardOffsets
	ldr r0, [sp, #8]
	lsl r7, r4, #1
	ldr r4, [r1, r0]
	mov r5, #0
	add r7, #8
_0205DA70:
	lsl r0, r5, #0x10
	lsr r1, r0, #0x10
	mov r0, #0x37
	lsl r0, r0, #8
	mul r0, r1
	add r0, #0x80
	add r0, r4, r0
	mov r1, r6
	mov r2, r7
	bl WriteToCardBackup
	cmp r0, #0
	bne _0205DA8E
	mov r0, #0
	str r0, [sp, #0x44]
_0205DA8E:
	add r5, r5, #1
	cmp r5, #4
	blo _0205DA70
	mov r0, r6
	bl _FreeHEAP_USER
	ldr r0, [sp, #0x44]
	cmp r0, #0
	bne _0205DAA4
	mov r0, #0
	str r0, [sp, #0x3c]
_0205DAA4:
	ldr r0, [sp, #0x40]
	add r0, r0, #1
	str r0, [sp, #0x40]
	cmp r0, #9
	blt _0205D9F0
	ldr r0, [sp, #0x3c]
	cmp r0, #0
	beq _0205DAB6
	b _0205DE5E
_0205DAB6:
	mov r0, #1
	str r0, [sp, #0x18]
	b _0205DE5E
_0205DABC:
	mov r0, #0
	str r0, [sp, #0x18]
	mov r0, #1
	str r0, [sp, #0x1c]
	b _0205DE56
_0205DAC6:
	ldr r0, [sp, #0x1c]
	mov r1, #1
	lsl r1, r0
	ldr r0, [sp, #4]
	tst r0, r1
	bne _0205DAD4
	b _0205DE50
_0205DAD4:
	ldr r0, [sp, #0x1c]
	mov r6, #0x37
	lsl r7, r0, #2
	ldr r0, =sSaveGameBlockCardOffsets
	mov r4, #0
	ldr r0, [r0, r7]
	add r5, sp, #0xa0
	str r0, [sp, #0x10]
	lsl r6, r6, #8
	b _0205DB0A
_0205DAE8:
	mov r1, r4
	mul r1, r6
	ldr r0, [sp, #0x10]
	add r1, #0x80
	add r0, r0, r1
	lsl r1, r4, #3
	add r1, r5, r1
	mov r2, #8
	bl ReadFromCardBackup
	cmp r0, #0
	bne _0205DB04
	mov r0, #0
	b _0205DB10
_0205DB04:
	add r0, r4, #1
	lsl r0, r0, #0x10
	lsr r4, r0, #0x10
_0205DB0A:
	cmp r4, #4
	blo _0205DAE8
	mov r0, #1
_0205DB10:
	cmp r0, #0
	bne _0205DB18
	mov r0, #2
	b _0205DE3E
_0205DB18:
	mov r4, #0
	add r2, sp, #0xa0
	add r1, sp, #0x90
_0205DB1E:
	lsl r0, r4, #3
	add r3, r2, r0
	lsl r0, r4, #2
	str r3, [r1, r0]
	add r0, r4, #1
	lsl r0, r0, #0x10
	lsr r4, r0, #0x10
	cmp r4, #4
	blo _0205DB1E
	mov r2, #0
_0205DB32:
	mov r5, #0
_0205DB34:
	mov r0, #0
	mov ip, r0
	lsl r6, r5, #2
	add r0, sp, #0x90
	add r4, r0, r6
	ldr r3, [r4, #4]
	ldr r0, [r0, r6]
	ldr r1, [r3, #4]
	ldr r6, [r0, #4]
	cmp r6, r1
	bls _0205DB50
	mov r1, #1
	mov ip, r1
	b _0205DB5C
_0205DB50:
	cmp r6, r1
	bne _0205DB5C
	cmp r0, r3
	bls _0205DB5C
	mov r1, #1
	mov ip, r1
_0205DB5C:
	mov r1, ip
	cmp r1, #0
	beq _0205DB66
	str r3, [r4]
	str r0, [r4, #4]
_0205DB66:
	add r0, r5, #1
	lsl r0, r0, #0x10
	lsr r5, r0, #0x10
	cmp r5, #3
	blt _0205DB34
	add r0, r2, #1
	lsl r0, r0, #0x10
	lsr r2, r0, #0x10
	cmp r2, #3
	blt _0205DB32
	ldr r0, =sSaveGameBlockSizes
	mov r6, #0
	ldr r5, [r0, r7]
	lsl r0, r5, #1
	str r0, [sp, #0xc]
	add r0, #8
	str r0, [sp, #0xc]
	str r0, [sp, #0x14]
	sub r0, #8
	str r0, [sp, #0x14]
_0205DB8E:
	ldr r0, [sp, #0xc]
	bl _AllocHeadHEAP_USER
	str r0, [sp, #0x24]
	mov r0, #0
	beq _0205DB9C
	str r0, [r0]
_0205DB9C:
	mov r0, #0x37
	lsl r0, r0, #8
	mov r1, r6
	mul r1, r0
	ldr r0, [sp, #0x10]
	add r1, #0x80
	add r0, r0, r1
	ldr r1, [sp, #0x24]
	ldr r2, [sp, #0xc]
	bl ReadFromCardBackup
	cmp r0, #0
	bne _0205DBBA
	mov r4, #2
	b _0205DC52
_0205DBBA:
	ldr r0, [sp, #0x14]
	mov r1, #2
	bl FX_DivS32
	mov r4, #0
	str r0, [sp, #0x30]
	mov r0, r4
	str r0, [sp, #0x28]
	ldr r0, [sp, #0x24]
	str r0, [sp, #0x50]
	add r0, #8
	str r0, [sp, #0x50]
_0205DBD2:
	ldr r0, [sp, #0x24]
	add r1, sp, #0x70
	ldr r0, [r0, #0]
	add r2, sp, #0x74
	str r0, [sp, #0x2c]
	ldr r0, [sp, #0x24]
	mov r3, #4
	ldr r0, [r0, #4]
	str r0, [sp, #0x74]
	mov r0, #0
	mvn r0, r0
	str r0, [sp, #0x70]
	ldr r0, [sp, #0x48]
	bl MATHi_CRC32UpdateRev
	ldr r2, [sp, #0x30]
	ldr r3, [sp, #0x28]
	ldr r0, [sp, #0x48]
	mul r3, r2
	ldr r2, [sp, #0x50]
	add r1, sp, #0x70
	add r2, r2, r3
	ldr r3, [sp, #0x30]
	bl MATHi_CRC32UpdateRev
	ldr r0, [sp, #0x70]
	mvn r1, r0
	ldr r0, [sp, #0x2c]
	cmp r0, r1
	bne _0205DC16
	ldr r0, [sp, #0x28]
	mov r1, #1
	lsl r1, r0
	orr r4, r1
_0205DC16:
	ldr r0, [sp, #0x28]
	add r0, r0, #1
	str r0, [sp, #0x28]
	cmp r0, #2
	blo _0205DBD2
	mov r0, #0
	beq _0205DC26
	str r4, [r0]
_0205DC26:
	cmp r4, #0
	bne _0205DC2E
	mov r4, #4
	b _0205DC52
_0205DC2E:
	cmp r4, #3
	beq _0205DC50
	mov r4, #3
	b _0205DC52
_0205DC50:
	mov r4, #0
_0205DC52:
	ldr r0, [sp, #0x24]
	bl _FreeHEAP_USER
	lsl r1, r6, #2
	add r0, sp, #0x80
	str r4, [r0, r1]
	add r0, r6, #1
	lsl r0, r0, #0x10
	lsr r6, r0, #0x10
	cmp r6, #4
	blo _0205DB8E
	mov r2, #0
	add r1, sp, #0x80
	b _0205DC80
_0205DC6E:
	lsl r0, r2, #2
	ldr r0, [r1, r0]
	cmp r0, #2
	bne _0205DC7A
	mov r0, #2
	b _0205DE3E
_0205DC7A:
	add r0, r2, #1
	lsl r0, r0, #0x10
	lsr r2, r0, #0x10
_0205DC80:
	cmp r2, #4
	blo _0205DC6E
	mov r2, #0
	add r0, sp, #0x80
	mov r3, #3
	b _0205DCAA
_0205DC8C:
	sub r1, r3, r2
	lsl r1, r1, #2
	ldr r4, [r0, r1]
	cmp r4, #0
	beq _0205DC9A
	cmp r4, #3
	bne _0205DCA4
_0205DC9A:
	add r0, sp, #0x90
	ldr r0, [r0, r1]
	ldr r0, [r0, #4]
	str r0, [sp, #0x38]
	b _0205DCAE
_0205DCA4:
	add r1, r2, #1
	lsl r1, r1, #0x10
	lsr r2, r1, #0x10
_0205DCAA:
	cmp r2, #4
	blo _0205DC8C
_0205DCAE:
	cmp r2, #4
	bne _0205DD5A
	mov r0, #1
	str r0, [sp, #0x20]
	ldr r0, =sSaveGameBlockStructOffsets
	lsl r4, r5, #1
	add r4, #8
	ldr r7, [r0, r7]
	mov r0, r4
	bl _AllocHeadHEAP_USER
	mov r6, r0
	mov r0, #0
	mov r1, r6
	mov r2, r4
	bl MIi_CpuClear16
	mov r0, #0
	str r0, [sp, #0x6c]
	sub r0, r0, #1
	str r0, [sp, #0x68]
	ldr r0, [sp, #0x48]
	add r1, sp, #0x68
	add r2, sp, #0x6c
	mov r3, #4
	bl MATHi_CRC32UpdateRev
	ldr r2, [sp]
	ldr r0, [sp, #0x48]
	add r1, sp, #0x68
	add r2, r2, r7
	mov r3, r5
	bl MATHi_CRC32UpdateRev
	ldr r0, [sp, #0x68]
	mov r4, #0
	mvn r0, r0
	str r0, [r6]
	mov r0, r6
	str r0, [sp, #0x54]
	add r0, #8
	str r4, [r6, #4]
	str r0, [sp, #0x54]
_0205DD04:
	ldr r0, [sp]
	mov r2, r5
	ldr r1, [sp, #0x54]
	mul r2, r4
	add r1, r1, r2
	add r0, r0, r7
	mov r2, r5
	bl MIi_CpuCopy16
	add r4, r4, #1
	cmp r4, #2
	blt _0205DD04
	mov r4, #0
	mov r7, #0x37
	mov r5, r4
	lsl r7, r7, #8
_0205DD24:
	lsl r0, r4, #0x10
	lsr r0, r0, #0x10
	mov r1, r0
	mul r1, r7
	ldr r0, [sp, #0x10]
	add r1, #0x80
	add r0, r0, r1
	ldr r2, [sp, #0xc]
	mov r1, r6
	bl WriteToCardBackup
	cmp r0, #0
	bne _0205DD40
	str r5, [sp, #0x20]
_0205DD40:
	add r4, r4, #1
	cmp r4, #4
	blo _0205DD24
	mov r0, r6
	bl _FreeHEAP_USER
	ldr r0, [sp, #0x20]
	cmp r0, #0
	bne _0205DD56
	mov r0, #1
	b _0205DE3E
_0205DD56:
	mov r0, #0
	b _0205DE3E
_0205DD5A:
	mov r0, #0
	str r0, [sp, #0x34]
	ldr r0, =sSaveGameBlockStructOffsets
	lsl r6, r5, #1
	ldr r0, [r0, r7]
	add r6, #8
	str r0, [sp, #0x58]
	mov r0, r6
	bl _AllocHeadHEAP_USER
	mov r4, r0
	mov r0, #0
	mov r1, r4
	mov r2, r6
	bl MIi_CpuClear16
	ldr r0, [sp, #0x38]
	add r1, sp, #0x64
	add r0, r0, #1
	str r0, [sp, #0x60]
	mov r0, #0
	mvn r0, r0
	str r0, [sp, #0x64]
	ldr r0, [sp, #0x48]
	add r2, sp, #0x60
	mov r3, #4
	bl MATHi_CRC32UpdateRev
	ldr r3, [sp]
	ldr r2, [sp, #0x58]
	ldr r0, [sp, #0x48]
	add r2, r3, r2
	add r1, sp, #0x64
	mov r3, r5
	bl MATHi_CRC32UpdateRev
	ldr r0, [sp, #0x64]
	mov r6, #0
	mvn r0, r0
	str r0, [r4]
	ldr r0, [sp, #0x38]
	add r0, r0, #1
	str r0, [r4, #4]
	mov r0, r4
	str r0, [sp, #0x5c]
	add r0, #8
	str r0, [sp, #0x5c]
_0205DDB8:
	ldr r1, [sp]
	ldr r0, [sp, #0x58]
	mov r2, r5
	add r0, r1, r0
	ldr r1, [sp, #0x5c]
	mul r2, r6
	add r1, r1, r2
	mov r2, r5
	bl MIi_CpuCopy16
	add r6, r6, #1
	cmp r6, #2
	blt _0205DDB8
	mov r5, #0
	add r6, sp, #0x90
	b _0205DE28
_0205DDD8:
	lsl r0, r5, #2
	mov r3, #0
	ldr r1, [r6, r0]
	b _0205DDF0
_0205DDE0:
	lsl r2, r3, #3
	add r0, sp, #0xa0
	add r0, r0, r2
	cmp r0, r1
	beq _0205DDF4
	add r0, r3, #1
	lsl r0, r0, #0x10
	lsr r3, r0, #0x10
_0205DDF0:
	cmp r3, #4
	blo _0205DDE0
_0205DDF4:
	lsl r1, r3, #2
	add r0, sp, #0x80
	ldr r0, [r0, r1]
	cmp r0, #0
	beq _0205DE02
	cmp r0, #3
	bne _0205DE22
_0205DE02:
	ldr r0, =sSaveGameBlockCardOffsets
	mov r1, #0x37
	lsl r1, r1, #8
	mul r1, r3
	ldr r0, [r0, r7]
	add r1, #0x80
	add r0, r0, r1
	ldr r2, [sp, #0xc]
	mov r1, r4
	bl WriteToCardBackup
	cmp r0, #0
	beq _0205DE22
	mov r0, #1
	str r0, [sp, #0x34]
	b _0205DE2C
_0205DE22:
	add r0, r5, #1
	lsl r0, r0, #0x10
	lsr r5, r0, #0x10
_0205DE28:
	cmp r5, #4
	blo _0205DDD8
_0205DE2C:
	mov r0, r4
	bl _FreeHEAP_USER
	ldr r0, [sp, #0x34]
	cmp r0, #0
	bne _0205DE3C
	mov r0, #1
	b _0205DE3E
_0205DE3C:
	mov r0, #0
_0205DE3E:
	cmp r0, #1
	beq _0205DE48
	cmp r0, #2
	beq _0205DE4C
	b _0205DE50
_0205DE48:
	str r0, [sp, #0x18]
	b _0205DE50
_0205DE4C:
	str r0, [sp, #0x18]
	b _0205DE5E
_0205DE50:
	ldr r0, [sp, #0x1c]
	add r0, r0, #1
	str r0, [sp, #0x1c]
_0205DE56:
	ldr r0, [sp, #0x1c]
	cmp r0, #9
	bge _0205DE5E
	b _0205DAC6
_0205DE5E:
	ldr r0, [sp, #0x48]
	cmp r0, #0
	beq _0205DE68
	bl _FreeHEAP_USER
_0205DE68:
	ldr r0, [sp, #0x18]
	add sp, #0xcc
	pop {r4, r5, r6, r7, pc}

// clang-format on
#endif
}

SaveErrorTypes SaveGame__SaveData2(SaveGame *work)
{
    SaveErrorTypes error     = SAVE_ERROR_NONE;
    MATHCRC32Table *crcTable = HeapAllocHead(HEAP_USER, sizeof(MATHCRC32Table));

    void *signature;
    u16 headerError;

    MATH_CRC32InitTable(crcTable);

    headerError = 0; // no issue!
    signature   = HeapAllocHead(HEAP_USER, sizeof(SAVEGAME_FILE_SIGNATURE));

    if (ReadFromCardBackup(0, signature, sizeof(SAVEGAME_FILE_SIGNATURE)))
    {
        s32 valid = STD_CompareNString(signature, aSonicRush2, sizeof(SAVEGAME_FILE_SIGNATURE)) == 0;

        if (valid == 0)
        {
            headerError = 1; // invalid signature
        }
    }
    else
    {
        headerError = 2; // can't read signature
    }

    HeapFree(HEAP_USER, signature);

    s32 new_var4 = 0;
    if (headerError != 0 && headerError != 1 && headerError == 2)
    {
        error = SAVE_ERROR_CANT_LOAD;
    }
    else
    {
        u8 new_var2 = new_var4; // this is needed to trick the compiler into compiling the 'id < 1' loop
        if (CanWriteToCard() == FALSE)
        {
            error = SAVE_ERROR_CANT_LOAD;
        }
        else
        {
            u32 id;
            for (id = new_var2; id < 1; id++)
            {
                sSaveWriteCallbackList[id](work, SAVE_BLOCK_FLAG_UNKNOWN | SAVE_BLOCK_FLAG_ALL);
            }

            BOOL success;
            s32 b;
            BOOL blockSuccess;

            blockSuccess = TRUE;
            for (b = 1; b < 9; b++)
            {
                success = TRUE;

                size_t size   = sSaveGameBlockSizes[b];
                size_t offset = sSaveGameBlockStructOffsets[b];

                size_t blockByteSize;
                size_t blockWriteSize;
                blockByteSize  = size << 1;
                blockWriteSize = blockByteSize + sizeof(SaveIOBlockHeader);

                SaveIOBlock *block = (SaveIOBlock *)HeapAllocHead(HEAP_USER, blockWriteSize);
                MI_CpuClear16(block, blockWriteSize);

                MATHCRC32Context context;
                u32 writeCount;
                writeCount = 0;
                MATH_CRC32Init(&context);
                MATH_CRC32Update(crcTable, &context, &writeCount, sizeof(writeCount));
                MATH_CRC32Update(crcTable, &context, (u8 *)work + offset, size);

                block->header.checksum   = MATH_CRC32GetHash(&context);
                block->header.writeCount = 0;
                u8 *save_ptr             = (u8 *)work;
                s32 i;
                for (i = 0; i < 2; i++)
                {
                    MI_CpuCopy16(save_ptr + offset, &block->data[size * i], size);
                }

                for (u32 s = 0; s < 4; s++)
                {
                    if (!WriteToCardBackup(sSaveGameBlockCardOffsets[b] + (SAVEGAME_FILE_PADDED_CARD_SIZE * (u16)s + SAVEGAME_PAGE_SIZE), block, sizeof(SaveIOBlockHeader) + 2 * size))
                        success = FALSE;
                }

                HeapFree(HEAP_USER, block);
                if (!success)
                    blockSuccess = FALSE;
            }

            if (!blockSuccess)
                error = SAVE_ERROR_INVALID_FORMAT;
        }
    }

    if (crcTable != NULL)
        HeapFree(HEAP_USER, crcTable);

    return error;
}

NONMATCH_FUNC SaveErrorTypes SaveGame__LoadData(SaveGame *work, u32 *corruptFlags, u32 *otherFlags)
{
    // https://decomp.me/scratch/0XtIL -> 59.33%
#ifdef NON_MATCHING
    *corruptFlags = 0;
    *otherFlags   = 0;

    MATHCRC32Table *crcTable = HeapAllocHead(HEAP_USER, sizeof(MATHCRC32Table));
    MATH_CRC32InitTable(crcTable);

    SaveGame *saveGame = HeapAllocHead(HEAP_USER, sizeof(SaveGame));
    ClearSaveBlocks(saveGame, SAVE_BLOCK_FLAG_ALL);

    SaveErrorTypes error = CheckSaveSignature();
    if (error == SAVE_ERROR_NONE)
    {
        for (s32 b = SAVE_BLOCK_SYSTEM; b < SAVE_BLOCK_COUNT; b++)
        {
            SaveBlockState state = LoadSaveBlock(crcTable, sSaveGameBlockCardOffsets[b], (u8 *)saveGame + sSaveGameBlockStructOffsets[b], sSaveGameBlockSizes[b]);

            if (state == SAVE_BLOCK_STATE_CANT_READ)
            {
                error = SAVE_ERROR_CANT_LOAD;
                break;
            }

            if (state == SAVE_BLOCK_STATE_DAMAGED)
                *otherFlags |= 1 << b;
            else if (state == SAVE_BLOCK_STATE_LOST)
                *corruptFlags |= 1 << b;
        }
    }

    if (error == SAVE_ERROR_INVALID_FORMAT || error == SAVE_ERROR_CANT_LOAD)
    {
        *corruptFlags = 0;
        *otherFlags   = 0;
        ClearSaveBlocks(saveGame, SAVE_BLOCK_FLAG_ALL);
    }

    for (s32 b = SAVE_BLOCK_SYSTEM; b < SAVE_BLOCK_COUNT; b++)
    {
        if (((1 << b) & *corruptFlags) == 0)
            MI_CpuCopy16((u8 *)saveGame + sSaveGameBlockStructOffsets[b], (u8 *)work + sSaveGameBlockStructOffsets[b], sSaveGameBlockSizes[b]);
    }

    for (u32 i = 0; i < ARRAY_COUNT(sSaveReadCallbackList); i++)
    {
        sSaveReadCallbackList[i](work);
    }

    if (crcTable != NULL)
        HeapFree(HEAP_USER, crcTable);

    if (saveGame != NULL)
        HeapFree(HEAP_USER, saveGame);

    return error;
#else
    // clang-format off
	push {r4, r5, r6, r7, lr}
	sub sp, #0x94
	str r1, [sp, #4]
	str r0, [sp]
	ldr r0, [sp, #4]
	mov r1, #0
	str r1, [r0]
	mov r0, r2
	str r1, [r0]
	mov r0, #1
	lsl r0, r0, #0xa
	str r2, [sp, #8]
	bl _AllocHeadHEAP_USER
	ldr r1, =0xEDB88320
	str r0, [sp, #0x44]
	bl MATHi_CRC32InitTableRev
	ldr r0, =0x00001A68
	bl _AllocHeadHEAP_USER
	str r0, [sp, #0x10]
	ldr r1, [sp, #0x10]
	ldr r2, =0x00001A68
	mov r0, #0
	bl MIi_CpuClear16
	mov r5, #0
	ldr r6, =0x000001FE
	ldr r4, =sSaveClearCallbackList
	b _0205E066
_0205E05A:
	lsl r2, r5, #2
	ldr r0, [sp, #0x10]
	ldr r2, [r4, r2]
	mov r1, r6
	blx r2
	add r5, r5, #1
_0205E066:
	cmp r5, #3
	blo _0205E05A
	mov r0, #0xc
	mov r7, #0
	bl _AllocHeadHEAP_USER
	mov r4, r0
	mov r0, r7
	mov r1, r4
	mov r2, #0xc
	bl ReadFromCardBackup
	cmp r0, #0
	beq _0205E09E
	ldr r1, =aSonicRush2
	mov r0, r4
	mov r2, #0xc
	bl STD_CompareNString
	cmp r0, #0
	bne _0205E094
	mov r0, #1
	b _0205E096
_0205E094:
	mov r0, r7
_0205E096:
	cmp r0, #0
	bne _0205E0A0
	mov r7, #1
	b _0205E0A0
_0205E09E:
	mov r7, #2
_0205E0A0:
	mov r0, r4
	bl _FreeHEAP_USER
	cmp r7, #0
	beq _0205E0B4
	cmp r7, #1
	beq _0205E0B2
	cmp r7, #2
	bne _0205E0B4
_0205E0B2:
	b _0205E3F6
_0205E0B4:
	mov r0, #1
	str r0, [sp, #0x40]
	b _0205E3EE
_0205E0BA:
	ldr r0, [sp, #0x40]
	mov r5, #0
	lsl r1, r0, #2
	ldr r0, =sSaveGameBlockCardOffsets
	str r5, [sp, #0x14]
	ldr r0, [r0, r1]
	mov r4, r5
	str r0, [sp, #0x38]
	ldr r0, =sSaveGameBlockSizes
	add r6, sp, #0x64
	ldr r0, [r0, r1]
	str r0, [sp, #0x3c]
	ldr r0, =sSaveGameBlockStructOffsets
	ldr r0, [r0, r1]
	str r0, [sp, #0x48]
	b _0205E100
_0205E0DA:
	mov r0, #0x37
	lsl r0, r0, #8
	mov r1, r4
	mul r1, r0
	ldr r0, [sp, #0x38]
	add r1, #0x80
	add r0, r0, r1
	lsl r1, r4, #3
	add r1, r6, r1
	mov r2, #8
	bl ReadFromCardBackup
	cmp r0, #0
	bne _0205E0FA
	mov r0, #0
	b _0205E106
_0205E0FA:
	add r0, r4, #1
	lsl r0, r0, #0x10
	lsr r4, r0, #0x10
_0205E100:
	cmp r4, #4
	blo _0205E0DA
	mov r0, #1
_0205E106:
	cmp r0, #0
	bne _0205E110
	mov r0, #2
	str r0, [sp, #0x14]
	b _0205E3AA
_0205E110:
	mov r4, #0
	add r2, sp, #0x64
	add r1, sp, #0x84
_0205E116:
	lsl r0, r4, #3
	add r3, r2, r0
	lsl r0, r4, #2
	str r3, [r1, r0]
	add r0, r4, #1
	lsl r0, r0, #0x10
	lsr r4, r0, #0x10
	cmp r4, #4
	blo _0205E116
	mov r5, #0
_0205E12A:
	mov r1, #0
_0205E12C:
	mov r0, #0
	mov ip, r0
	lsl r6, r1, #2
	add r0, sp, #0x84
	add r0, r0, r6
	add r2, sp, #0x84
	ldr r4, [r0, #4]
	ldr r2, [r2, r6]
	ldr r3, [r4, #4]
	ldr r6, [r2, #4]
	cmp r6, r3
	bls _0205E14A
	mov r3, #1
	mov ip, r3
	b _0205E156
_0205E14A:
	cmp r6, r3
	bne _0205E156
	cmp r2, r4
	bls _0205E156
	mov r3, #1
	mov ip, r3
_0205E156:
	mov r3, ip
	cmp r3, #0
	beq _0205E160
	str r4, [r0]
	str r2, [r0, #4]
_0205E160:
	add r0, r1, #1
	lsl r0, r0, #0x10
	lsr r1, r0, #0x10
	cmp r1, #3
	blt _0205E12C
	add r0, r5, #1
	lsl r0, r0, #0x10
	lsr r5, r0, #0x10
	cmp r5, #3
	blt _0205E12A
	ldr r0, [sp, #0x3c]
	lsl r0, r0, #1
	str r0, [sp, #0x1c]
	add r0, #8
	str r0, [sp, #0x1c]
	bl _AllocHeadHEAP_USER
	mov r5, r0
	ldr r0, [sp, #0x1c]
	mov r4, #0
	str r0, [sp, #0xc]
	sub r0, #8
	str r0, [sp, #0xc]
	mov r0, r5
	str r0, [sp, #0x4c]
	add r0, #8
	str r0, [sp, #0x4c]
	b _0205E2A0
_0205E198:
	mov r0, #3
	sub r0, r0, r4
	lsl r0, r0, #0x10
	lsr r2, r0, #0xe
	add r0, sp, #0x84
	mov r1, #0
	ldr r0, [r0, r2]
	b _0205E1B8
_0205E1A8:
	lsl r3, r1, #3
	add r2, sp, #0x64
	add r2, r2, r3
	cmp r2, r0
	beq _0205E1BC
	add r1, r1, #1
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
_0205E1B8:
	cmp r1, #4
	blo _0205E1A8
_0205E1BC:
	mov r0, #0x37
	mov r2, r1
	lsl r0, r0, #8
	mul r2, r0
	ldr r0, [sp, #0x38]
	add r2, #0x80
	add r0, r0, r2
	ldr r2, [sp, #0x1c]
	mov r1, r5
	mov r6, #0
	bl ReadFromCardBackup
	cmp r0, #0
	bne _0205E1DE
	mov r0, #2
	str r0, [sp, #0x18]
	b _0205E24E
_0205E1DE:
	ldr r0, [sp, #0xc]
	mov r1, #2
	bl FX_DivS32
	str r0, [sp, #0x28]
	mov r0, r6
	str r0, [sp, #0x20]
_0205E1EC:
	ldr r0, [r5, #0]
	add r1, sp, #0x54
	str r0, [sp, #0x24]
	ldr r0, [r5, #4]
	add r2, sp, #0x58
	str r0, [sp, #0x58]
	mov r0, #0
	mvn r0, r0
	str r0, [sp, #0x54]
	ldr r0, [sp, #0x44]
	mov r3, #4
	bl MATHi_CRC32UpdateRev
	ldr r2, [sp, #0x28]
	ldr r3, [sp, #0x20]
	ldr r0, [sp, #0x44]
	mul r3, r2
	ldr r2, [sp, #0x4c]
	add r1, sp, #0x54
	add r2, r2, r3
	ldr r3, [sp, #0x28]
	bl MATHi_CRC32UpdateRev
	ldr r0, [sp, #0x54]
	mvn r1, r0
	ldr r0, [sp, #0x24]
	cmp r0, r1
	bne _0205E22C
	ldr r0, [sp, #0x20]
	mov r1, #1
	lsl r1, r0
	orr r6, r1
_0205E22C:
	ldr r0, [sp, #0x20]
	add r0, r0, #1
	str r0, [sp, #0x20]
	cmp r0, #2
	blo _0205E1EC
	cmp r6, #0
	bne _0205E240
	mov r0, #4
	str r0, [sp, #0x18]
	b _0205E24E
_0205E240:
	cmp r6, #3
	beq _0205E24A
	mov r0, #3
	str r0, [sp, #0x18]
	b _0205E24E
_0205E24A:
	mov r0, #0
	str r0, [sp, #0x18]
_0205E24E:
	ldr r0, [sp, #0x18]
	cmp r0, #0
	beq _0205E258
	cmp r0, #3
	bne _0205E292
_0205E258:
	mov r1, #0
	mov r0, #1
	b _0205E26C
_0205E25E:
	mov r2, r0
	lsl r2, r1
	tst r2, r6
	bne _0205E270
	add r1, r1, #1
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
_0205E26C:
	cmp r1, #2
	blo _0205E25E
_0205E270:
	ldr r0, [sp, #0x3c]
	mov r2, r5
	add r2, #8
	mul r1, r0
	add r0, r2, r1
	ldr r2, [sp, #0x10]
	ldr r1, [sp, #0x48]
	add r1, r2, r1
	ldr r2, [sp, #0x3c]
	bl MIi_CpuCopy16
	ldr r0, [sp, #0x18]
	cmp r0, #3
	bne _0205E2A6
	mov r0, #3
	str r0, [sp, #0x14]
	b _0205E2A6
_0205E292:
	cmp r0, #4
	bne _0205E29A
	mov r0, #3
	str r0, [sp, #0x14]
_0205E29A:
	add r0, r4, #1
	lsl r0, r0, #0x10
	lsr r4, r0, #0x10
_0205E2A0:
	cmp r4, #4
	bhs _0205E2A6
	b _0205E198
_0205E2A6:
	cmp r4, #4
	bne _0205E2B0
	mov r0, #4
	str r0, [sp, #0x14]
	b _0205E3AA
_0205E2B0:
	mov r0, r5
	str r0, [sp, #0x50]
	add r0, #8
	str r0, [sp, #0x50]
	b _0205E3A6
_0205E2BA:
	mov r0, #3
	sub r0, r0, r4
	lsl r0, r0, #0x10
	lsr r2, r0, #0xe
	add r0, sp, #0x84
	mov r1, #0
	ldr r0, [r0, r2]
	b _0205E2DA
_0205E2CA:
	lsl r3, r1, #3
	add r2, sp, #0x64
	add r2, r2, r3
	cmp r2, r0
	beq _0205E2DE
	add r1, r1, #1
	lsl r1, r1, #0x10
	lsr r1, r1, #0x10
_0205E2DA:
	cmp r1, #4
	blo _0205E2CA
_0205E2DE:
	mov r0, #0
	beq _0205E2E4
	str r0, [r0]
_0205E2E4:
	mov r0, #0x37
	mov r2, r1
	lsl r0, r0, #8
	mul r2, r0
	ldr r0, [sp, #0x38]
	add r2, #0x80
	add r0, r0, r2
	ldr r2, [sp, #0x1c]
	mov r1, r5
	bl ReadFromCardBackup
	cmp r0, #0
	bne _0205E324
	mov r0, #2
	b _0205E396
_0205E324:
	ldr r0, [sp, #0xc]
	mov r1, #2
	bl FX_DivS32
	mov r6, #0
	str r0, [sp, #0x34]
	mov r0, r6
	str r0, [sp, #0x2c]
_0205E334:
	ldr r0, [r5, #0]
	add r1, sp, #0x5c
	str r0, [sp, #0x30]
	ldr r0, [r5, #4]
	add r2, sp, #0x60
	str r0, [sp, #0x60]
	mov r0, #0
	mvn r0, r0
	str r0, [sp, #0x5c]
	ldr r0, [sp, #0x44]
	mov r3, #4
	bl MATHi_CRC32UpdateRev
	ldr r2, [sp, #0x34]
	ldr r3, [sp, #0x2c]
	ldr r0, [sp, #0x44]
	mul r3, r2
	ldr r2, [sp, #0x50]
	add r1, sp, #0x5c
	add r2, r2, r3
	ldr r3, [sp, #0x34]
	bl MATHi_CRC32UpdateRev
	ldr r0, [sp, #0x5c]
	mvn r1, r0
	ldr r0, [sp, #0x30]
	cmp r0, r1
	bne _0205E374
	ldr r0, [sp, #0x2c]
	mov r1, #1
	lsl r1, r0
	orr r6, r1
_0205E374:
	ldr r0, [sp, #0x2c]
	add r0, r0, #1
	str r0, [sp, #0x2c]
	cmp r0, #2
	blo _0205E334
	mov r0, #0
	beq _0205E384
	str r6, [r0]
_0205E384:
	cmp r6, #0
	bne _0205E38C
	mov r0, #4
	b _0205E396
_0205E38C:
	cmp r6, #3
	beq _0205E394
	mov r0, #3
	b _0205E396
_0205E394:
	mov r0, #0
_0205E396:
	sub r0, r0, #3
	cmp r0, #1
	bhi _0205E3A0
	mov r0, #3
	str r0, [sp, #0x14]
_0205E3A0:
	add r0, r4, #1
	lsl r0, r0, #0x10
	lsr r4, r0, #0x10
_0205E3A6:
	cmp r4, #4
	blo _0205E2BA
_0205E3AA:
	cmp r5, #0
	beq _0205E3B4
	mov r0, r5
	bl _FreeHEAP_USER
_0205E3B4:
	ldr r0, [sp, #0x14]
	cmp r0, #2
	bne _0205E3BE
	mov r7, #2
	b _0205E3F6
_0205E3BE:
	cmp r0, #3
	bne _0205E3D4
	ldr r0, [sp, #8]
	mov r1, #1
	ldr r2, [r0, #0]
	ldr r0, [sp, #0x40]
	lsl r1, r0
	ldr r0, [sp, #8]
	orr r1, r2
	str r1, [r0]
	b _0205E3E8
_0205E3D4:
	cmp r0, #4
	bne _0205E3E8
	ldr r0, [sp, #4]
	mov r1, #1
	ldr r2, [r0, #0]
	ldr r0, [sp, #0x40]
	lsl r1, r0
	ldr r0, [sp, #4]
	orr r1, r2
	str r1, [r0]
_0205E3E8:
	ldr r0, [sp, #0x40]
	add r0, r0, #1
	str r0, [sp, #0x40]
_0205E3EE:
	ldr r0, [sp, #0x40]
	cmp r0, #9
	bge _0205E3F6
	b _0205E0BA
_0205E3F6:
	cmp r7, #1
	beq _0205E3FE
	cmp r7, #2
	bne _0205E428
_0205E3FE:
	ldr r1, [sp, #4]
	mov r0, #0
	str r0, [r1]
	ldr r1, [sp, #8]
	ldr r2, =0x00001A68
	str r0, [r1]
	ldr r1, [sp, #0x10]
	bl MIi_CpuClear16
	mov r4, #0
	ldr r6, =0x000001FE
	ldr r5, =sSaveClearCallbackList
	b _0205E424
_0205E418:
	lsl r2, r4, #2
	ldr r0, [sp, #0x10]
	ldr r2, [r5, r2]
	mov r1, r6
	blx r2
	add r4, r4, #1
_0205E424:
	cmp r4, #3
	blo _0205E418
_0205E428:
	mov r4, #1
	ldr r6, =sSaveGameBlockStructOffsets
	mov r5, r4
_0205E42E:
	ldr r0, [sp, #4]
	ldr r1, [r0, #0]
	mov r0, r5
	lsl r0, r4
	tst r0, r1
	bne _0205E44E
	lsl r2, r4, #2
	ldr r3, [r6, r2]
	ldr r0, [sp, #0x10]
	ldr r1, [sp]
	add r0, r0, r3
	add r1, r1, r3
	ldr r3, =sSaveGameBlockSizes
	ldr r2, [r3, r2]
	bl MIi_CpuCopy16
_0205E44E:
	add r4, r4, #1
	cmp r4, #9
	blt _0205E42E
	mov r4, #0
	ldr r5, =sSaveReadCallbackList
	b _0205E464
_0205E45A:
	lsl r1, r4, #2
	ldr r0, [sp]
	ldr r1, [r5, r1]
	blx r1
	add r4, r4, #1
_0205E464:
	cmp r4, #1
	blo _0205E45A
	ldr r0, [sp, #0x44]
	cmp r0, #0
	beq _0205E472
	bl _FreeHEAP_USER
_0205E472:
	ldr r0, [sp, #0x10]
	cmp r0, #0
	beq _0205E47C
	bl _FreeHEAP_USER
_0205E47C:
	mov r0, r7
	add sp, #0x94
	pop {r4, r5, r6, r7, pc}

// clang-format on
#endif
}

// The original's assembly is in asm/game/save/saveGame_LoadData2.s: mwcc can't build it as the inline assembly of a function.
// https://decomp.me/scratch/3UIwx -> 80.24%
#ifdef NON_MATCHING
// Repairs the blocks asked for in the card. A block with no good copy is made anew, empty.
SaveErrorTypes SaveGame__LoadData2(u32 flags)
{
    SaveErrorTypes error     = SAVE_ERROR_NONE;
    MATHCRC32Table *crcTable = HeapAllocHead(HEAP_USER, sizeof(MATHCRC32Table));
    MATH_CRC32InitTable(crcTable);

    for (s32 b = SAVE_BLOCK_SYSTEM; b < SAVE_BLOCK_COUNT; b++)
    {
        if ((flags & (1 << b)) == 0)
            continue;

        size_t size       = sSaveGameBlockSizes[b];
        size_t cardOffset = sSaveGameBlockCardOffsets[b];

        if (!RepairSaveBlock(crcTable, cardOffset, size))
        {
            error = SAVE_ERROR_CANT_LOAD;
            break;
        }

        SaveErrorTypes blockError;
        void *data           = HeapAllocHead(HEAP_USER, size);
        SaveBlockState state = LoadSaveBlock(crcTable, cardOffset, data, size);

        if (state == SAVE_BLOCK_STATE_CANT_READ)
        {
            blockError = SAVE_ERROR_CANT_LOAD;
        }
        else
        {
            if (state == SAVE_BLOCK_STATE_LOST)
            {
                SaveGame *emptySave;
#ifdef RUSH_BUG_FIX
                emptySave = HeapAllocHead(HEAP_USER, sizeof(*emptySave));
#else
                // This allocation is incorrectly sized: it should be sizeof(*emptySave)
                // However it was likely written as sizeof(emptySave) by mistake
                emptySave = HeapAllocHead(HEAP_USER, sizeof(emptySave));
#endif
                ClearSaveBlocks(emptySave, 1 << b);
                MI_CpuCopy16((u8 *)emptySave + sSaveGameBlockStructOffsets[b], data, size);
                HeapFree(HEAP_USER, emptySave);
            }

            blockError = RestoreSaveBlock(crcTable, cardOffset, data, size);
        }

        if (data != NULL)
            HeapFree(HEAP_USER, data);

        if (blockError != SAVE_ERROR_NONE)
            error = blockError;

        if (blockError == SAVE_ERROR_CANT_LOAD)
            break;
    }

    if (crcTable != NULL)
        HeapFree(HEAP_USER, crcTable);

    return error;
}
#endif

#include <nitro/codereset.h>

#endif