#ifndef RUSH_VSSUBMENUS_H
#define RUSH_VSSUBMENUS_H

#include <global.h>
#include <game/system/task.h>

// The screens the versus menu opens: the connection screen (src/menu/vsConnectionMenu.c) and those of the friends,
// which are online only and still assembly (asm/menu/vsFriendsListMenu.s, vsRegisterFriendCodeMenu.s and
// friendCodeMenu.s), their work areas declared here by size alone.

// --------------------
// CONSTANTS
// --------------------

// what VSConnectionMenu__Create is asked for
#define VSCONNECTION_RING_BATTLE  0x0004 // else a race
#define VSCONNECTION_FRIENDS      0x0010 // online: with friends, else with anyone
#define VSCONNECTION_SEARCH_ROOMS 0x0100 // wireless: join a room, else make one
#define VSCONNECTION_HOST_ROOM    0x8000
#define VSCONNECTION_DOWNLOADPLAY 0x8001
#define VSCONNECTION_ONLINE       0x8002

#define VSFRIENDLISTMENU_SIZE 0x250

// --------------------
// ENUMS
// --------------------

// VSConnectionMenu__GetResult
enum VSConnectionResult_
{
    VSCONNECTION_RESULT_NONE,
    VSCONNECTION_RESULT_MATCHED,
    VSCONNECTION_RESULT_CANCELED,
    VSCONNECTION_RESULT_NETWORK_ERROR,
    VSCONNECTION_RESULT_SAVE_ERROR, //? it leaves for the corrupt save warning
};
typedef s32 VSConnectionResult;

// --------------------
// STRUCTS
// --------------------

typedef struct VSConnectionMenu_ VSConnectionMenu;

typedef struct VSFriendListMenu_
{
    u8 unknown[VSFRIENDLISTMENU_SIZE];
} VSFriendListMenu;

typedef struct VSRegisterFriendCodeMenu_
{
    u32 unknown[2];
} VSRegisterFriendCodeMenu;

typedef struct VSViewFriendCodeMenu_
{
    u32 unknown[2];
} VSViewFriendCodeMenu;

// --------------------
// FUNCTIONS
// --------------------

VSConnectionMenu *VSConnectionMenu__LoadAssets(void);
void VSConnectionMenu__ReleaseAssets(VSConnectionMenu *work);
void VSConnectionMenu__Create(VSConnectionMenu *work, u32 flags);
BOOL VSConnectionMenu__IsFinished(VSConnectionMenu *work); // is it finished?
u32 VSConnectionMenu__GetFlags(VSConnectionMenu *work);  // the flags it was asked for
VSConnectionResult VSConnectionMenu__GetResult(VSConnectionMenu *work);

NOT_DECOMPILED void VSFriendListMenu__LoadAssets(VSFriendListMenu *work);
NOT_DECOMPILED void VSFriendListMenu__ReleaseAssets(VSFriendListMenu *work);
NOT_DECOMPILED void VSFriendListMenu__Create(VSFriendListMenu *work, s32 unknown);
NOT_DECOMPILED BOOL VSFriendListMenu__Func_2171368(VSFriendListMenu *work); // is it closed?
NOT_DECOMPILED BOOL VSFriendListMenu__Func_217137C(VSFriendListMenu *work); // was the list changed?

NOT_DECOMPILED void VSRegisterFriendCodeMenu__Init(VSRegisterFriendCodeMenu *work);
NOT_DECOMPILED void VSRegisterFriendCodeMenu__Release(VSRegisterFriendCodeMenu *work);
NOT_DECOMPILED void VSRegisterFriendCodeMenu__Create(VSRegisterFriendCodeMenu *work, s32 unknown);
NOT_DECOMPILED BOOL VSRegisterFriendCodeMenu__IsActive(VSRegisterFriendCodeMenu *work); //? true once it has finished
NOT_DECOMPILED BOOL VSRegisterFriendCodeMenu__Func_2172A18(VSRegisterFriendCodeMenu *work); // was a friend added?

NOT_DECOMPILED void VSViewFriendCodeMenu__LoadAssets(VSViewFriendCodeMenu *work);
NOT_DECOMPILED void VSViewFriendCodeMenu__ReleaseAssets(VSViewFriendCodeMenu *work);
NOT_DECOMPILED void VSViewFriendCodeMenu__Create(VSViewFriendCodeMenu *work, s32 unknown);
NOT_DECOMPILED BOOL VSViewFriendCodeMenu__IsActive(VSViewFriendCodeMenu *work); //? true once it has finished

#endif // !RUSH_VSSUBMENUS_H
