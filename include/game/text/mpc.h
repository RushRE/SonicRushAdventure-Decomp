#ifndef RUSH_MPCFILE_H
#define RUSH_MPCFILE_H

#include <global.h>

#ifdef __cplusplus
extern "C"
{
#endif

// --------------------
// CONSTANTS
// --------------------

// how many characters past 'specialCharValue' are commands of the text itself; the ones after are for whoever shows it
#define MPC_SPECIAL_CHARACTER_COUNT 3

// --------------------
// ENUMS
// --------------------

// what MPC__GetSpecialCharacter gives for the commands of the text itself
enum MPCCommand_
{
    MPC_COMMAND_NEW_LINE,
    MPC_COMMAND_DIALOG_END,   // there is another dialog after this one
    MPC_COMMAND_SEQUENCE_END, // it was the last dialog
};

// --------------------
// STRUCTS
// --------------------

typedef struct MPCHeader_
{
    u32 signature;
    u16 specialCharValue; // the last character that is in the font
    u16 unknown;
    u16 charSize; // bits a character takes
    u16 sequenceCount;
    u16 dialogCount;
    u16 lineCount;
    u32 sequenceBlockOffset; // MPCSequence, from the start of the file
    u32 dialogBlockOffset;   // MPCDialog
    u32 linesBlockOffset;    // MPCLine
    u32 textBlockOffset;     // the characters of everything, one after the other, 'charSize' bits each
} MPCHeader;

typedef struct MPCSequence_
{
    u16 dialogCount;
    u16 firstDialog;
    u32 textStart; // first character
} MPCSequence;

typedef struct MPCDialog_
{
    u16 lineCount;
    u16 firstLine;
} MPCDialog;

typedef struct MPCLine_
{
    u16 length;
    u16 textStart; // first character, from the sequence's
} MPCLine;

// --------------------
// FUNCTIONS
// --------------------

u32 MPC__GetSequenceCount(void *mpc);
u32 MPC__GetSequenceDialogCount(void *mpc, s32 sequenceID);
u32 MPC__GetDialogLength(void *mpc, s32 sequenceID, s32 dialogID);
u32 MPC__GetDialogLineCount(void *mpc, s32 sequenceID, s32 dialogID);
u32 MPC__GetLineLength(void *mpc, s32 sequenceID, s32 dialogID, s32 lineID);
u32 MPC__GetCharacterFromOffset(void *mpc, s32 sequenceID, s32 dialogID, s32 lineID, u16 textOffset);
u32 MPC__GetText(void *mpc, s32 sequenceID, s32 dialogID, s32 lineID, u16 textOffset, u16 length, u16 *text);
BOOL MPC__IsSpecialCharacter(void *mpc, u16 character);
BOOL MPC__ShouldRunCallback(void *mpc, u16 character);
BOOL MPC__CheckRegularCharacter(void *mpc, u16 character);
s32 MPC__GetSpecialCharacter(void *mpc, u16 character);
u16 MPC__GetCharacter(u32 *charData, s32 charID, s32 charSize);
void MPC__GetCharacters(u32 *charData, s32 charID, s32 charSize, s32 textLen, u16 *text);

#ifdef __cplusplus
}
#endif

#endif // RUSH_MPCFILE_H
