#ifndef RUSH_STAGECLEAR_H
#define RUSH_STAGECLEAR_H

#include <global.h>

#ifdef __cplusplus
extern "C"
{
#endif

// The results shown after a stage

// --------------------
// FUNCTIONS
// --------------------

void StageClear__Create(void);

// Gets files of an archive: pairs of where to put a file and its name or number, ended by NULL
void StageClear__LoadFiles(void *archive, ...);

#ifdef __cplusplus
}
#endif

#endif // !RUSH_STAGECLEAR_H
