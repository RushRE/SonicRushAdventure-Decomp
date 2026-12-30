#ifndef RUSH_TIMEATTACKRANKLIST_H
#define RUSH_TIMEATTACKRANKLIST_H

#include <game/graphics/sprite.h>
#include <game/graphics/spritePicture.h>
#include <game/system/task.h>
#include <game/text/fontFile.h>

#ifdef __cplusplus
extern "C"
{
#endif

// The five best times of a stage

// --------------------
// CONSTANTS
// --------------------

#define TIMEATTACKRANKLIST_RANK_COUNT 5

// The work has room for more than what is used
#define TIMEATTACKRANKLIST_FILE_MAX    3
#define TIMEATTACKRANKLIST_PICTURE_MAX 8
#define TIMEATTACKRANKLIST_RECORD_MAX  8
#define TIMEATTACKRANKLIST_LINE_MAX    10

// --------------------
// ENUMS
// --------------------

enum TimeAttackRankListFlags_
{
    TIMEATTACKRANKLIST_FLAG_CREATED = 1 << 0,
    TIMEATTACKRANKLIST_FLAG_VISIBLE = 1 << 1,
};
typedef u32 TimeAttackRankListFlags;

enum TimeAttackRankListSprite_
{
    TIMEATTACKRANKLIST_SPRITE_LINE_CHOSEN, // what is behind each line
    TIMEATTACKRANKLIST_SPRITE_LINE,
    TIMEATTACKRANKLIST_SPRITE_RANK_1,
    TIMEATTACKRANKLIST_SPRITE_RANK_2,
    TIMEATTACKRANKLIST_SPRITE_RANK_3,
    TIMEATTACKRANKLIST_SPRITE_RANK_4,
    TIMEATTACKRANKLIST_SPRITE_RANK_5,

    TIMEATTACKRANKLIST_SPRITE_COUNT,
};

// --------------------
// STRUCTS
// --------------------

typedef struct TimeAttackRankListRecord_
{
    u32 time; // in frames, 0 without one
    u32 character;
} TimeAttackRankListRecord;

typedef struct TimeAttackRankList_
{
    Task *taskAnimate;
    Task *taskDraw;
    s32 unknown; // nothing reads it
    TimeAttackRankListFlags flags;
    BOOL useEngineB;
    u16 paletteRow; // the first of its rows
    u16 field_16;
    u32 field_18;
    SpritePicture timePicture[TIMEATTACKRANKLIST_PICTURE_MAX];
    void *files[TIMEATTACKRANKLIST_FILE_MAX]; // the archive, and the sprites that are in it
    AnimatorSprite animators[TIMEATTACKRANKLIST_SPRITE_COUNT];
    TimeAttackRankListRecord records[TIMEATTACKRANKLIST_RECORD_MAX];
    u16 chosenRank; // from 1, 0 for none
    Vec2Fx16 linePos[TIMEATTACKRANKLIST_LINE_MAX];
    HitboxRect area; // where the lines go
    Task *slideTasks[TIMEATTACKRANKLIST_LINE_MAX];
} TimeAttackRankList;

// --------------------
// FUNCTIONS
// --------------------

void TimeAttackRankList__Init(TimeAttackRankList *work);
void TimeAttackRankList__Destroy(TimeAttackRankList *work);
void TimeAttackRankList__Create(TimeAttackRankList *work, s32 unknown, BOOL useEngineB, u32 oamPriority, u16 paletteRow, FontFile *font);
void TimeAttackRankList__SetRecord(TimeAttackRankList *work, u16 id, u32 time, u32 character);
void TimeAttackRankList__PrintRecords(TimeAttackRankList *work, FontFile *font);
void TimeAttackRankList__SlideIn(TimeAttackRankList *work);
void TimeAttackRankList__SlideOut(TimeAttackRankList *work);
BOOL TimeAttackRankList__IsHidden(TimeAttackRankList *work);

#ifdef __cplusplus
}
#endif

#endif // RUSH_TIMEATTACKRANKLIST_H
