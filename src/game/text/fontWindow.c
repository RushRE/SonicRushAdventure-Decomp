#include <game/text/fontWindow.h>
#include <game/file/fsRequest.h>
#include <game/graphics/background.h>
#include <game/graphics/vramSystem.h>
#include <game/system/allocator.h>

// --------------------
// CONSTANTS
// --------------------

// the files of the frame archive go in pairs, one for each window
#define MW_FRAME_FILE_PALETTE_ANIMATION(id) (2 * (id))
#define MW_FRAME_FILE_BACKGROUND(id)        (2 * (id) + 1)

// --------------------
// VARIABLES
// --------------------

const char *winSimpleArchivePath = "narc/win_simple_lz7.narc";
char mwFrameArchivePath[]        = "narc/mw_frame_lz7.narc";
char windowArchiveName[]         = "mwm"; // what the archives are mounted as

// --------------------
// INLINE FUNCTIONS
// --------------------

RUSH_INLINE void *GetArchiveFile(void *archiveFile, u32 fileID)
{
    NNSFndArchive arc;

    if (archiveFile == NULL)
        return NULL;

    if (!NNS_FndMountArchive(&arc, windowArchiveName, archiveFile))
        return NULL;

    void *file = NNS_FndGetArchiveFileByIndex(&arc, fileID);
    NNS_FndUnmountArchive(&arc);

    return file;
}

// --------------------
// FUNCTIONS
// --------------------

NONMATCH_FUNC void FontWindow__Init(FontWindow *work)
{
#ifdef NON_MATCHING
    FontFile__Init(&work->font);

    work->fontFileData = NULL;
    work->filePath     = NULL;
    work->dmaID        = 0;

    FontDMAControl__Init(&work->dmaControl);

    MI_CpuClear32(&work->archives[FONTWINDOW_ARCHIVE_WIN_SIMPLE], sizeof(work->archives[FONTWINDOW_ARCHIVE_WIN_SIMPLE]));
    work->archives[FONTWINDOW_ARCHIVE_MW_FRAME] = NULL;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl FontFile__Init
	mov r1, #0
	str r1, [r4, #0x8c]
	str r1, [r4, #0x90]
	add r0, r4, #0x98
	strh r1, [r4, #0x94]
	bl FontDMAControl__Init
	add r1, r4, #0xa8
	mov r0, #0
	mov r2, #4
	bl MIi_CpuClear32
	mov r0, #0
	str r0, [r4, #0xac]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Uses a font that is already in memory.
NONMATCH_FUNC void FontWindow__LoadFromMemory(FontWindow *work, void *fontData, BOOL loadWinSimple)
{
#ifdef NON_MATCHING
    FontWindow__Release(work);

    work->fontFileData = fontData;
    work->filePath     = NULL;

    if (work->fontFileData != NULL)
        FontFile__InitFromHeader(&work->font, work->fontFileData);

    FontDMAControl__InitWithParams(&work->dmaControl, GRAPHICS_ENGINE_A, BACKGROUND_0, FONTDMACONTROL_TYPE_Y);

    if (loadWinSimple)
        FSRequestArchive(winSimpleArchivePath, &work->archives[FONTWINDOW_ARCHIVE_WIN_SIMPLE], TRUE);

    work->archives[FONTWINDOW_ARCHIVE_MW_FRAME] = NULL;
#else
    // clang-format off
	stmdb sp!, {r4, r5, r6, lr}
	mov r4, r0
	mov r6, r1
	mov r5, r2
	bl FontWindow__Release
	str r6, [r4, #0x8c]
	mov r0, #0
	str r0, [r4, #0x90]
	ldr r1, [r4, #0x8c]
	cmp r1, #0
	beq _02058044
	mov r0, r4
	bl FontFile__InitFromHeader
_02058044:
	mov r1, #0
	mov r2, r1
	add r0, r4, #0x98
	mov r3, #1
	bl FontDMAControl__InitWithParams
	cmp r5, #0
	beq _02058098
	ldr r0, =winSimpleArchivePath
	mvn r1, #0
	ldr r0, [r0, #0]
	bl FSRequestFileSync
	mov r5, r0
	ldr r0, [r5, #0]
	mov r0, r0, lsr #8
	bl _AllocHeadHEAP_USER
	str r0, [r4, #0xa8]
	mov r1, r0
	mov r0, r5
	bl RenderCore_CPUCopyCompressed
	mov r0, r5
	bl _FreeHEAP_USER
_02058098:
	mov r0, #0
	str r0, [r4, #0xac]
	ldmia sp!, {r4, r5, r6, pc}
// clang-format on
#endif
}

// Uses the font of the file 'path'. For 'mode', see FontFileMode.
NONMATCH_FUNC void FontWindow__LoadFromFile(FontWindow *work, const char *path, u32 mode, BOOL loadWinSimple)
{
#ifdef NON_MATCHING
    FontWindow__Release(work);

    work->fontFileData = NULL;
    work->filePath     = path;

    if (work->filePath != NULL)
        FontFile__InitFromPath(&work->font, path, mode);

    FontDMAControl__InitWithParams(&work->dmaControl, GRAPHICS_ENGINE_A, BACKGROUND_0, FONTDMACONTROL_TYPE_Y);

    if (loadWinSimple)
        FSRequestArchive(winSimpleArchivePath, &work->archives[FONTWINDOW_ARCHIVE_WIN_SIMPLE], TRUE);

    work->archives[FONTWINDOW_ARCHIVE_MW_FRAME] = NULL;
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, r6, r7, lr}
	mov r4, r0
	mov r7, r1
	mov r6, r2
	mov r5, r3
	bl FontWindow__Release
	mov r0, #0
	str r0, [r4, #0x8c]
	movs r1, r7
	str r7, [r4, #0x90]
	beq _020580E0
	mov r0, r4
	mov r2, r6
	bl FontFile__InitFromPath
_020580E0:
	mov r1, #0
	mov r2, r1
	add r0, r4, #0x98
	mov r3, #1
	bl FontDMAControl__InitWithParams
	cmp r5, #0
	beq _02058134
	ldr r0, =winSimpleArchivePath
	mvn r1, #0
	ldr r0, [r0, #0]
	bl FSRequestFileSync
	mov r5, r0
	ldr r0, [r5, #0]
	mov r0, r0, lsr #8
	bl _AllocHeadHEAP_USER
	str r0, [r4, #0xa8]
	mov r1, r0
	mov r0, r5
	bl RenderCore_CPUCopyCompressed
	mov r0, r5
	bl _FreeHEAP_USER
_02058134:
	mov r0, #0
	str r0, [r4, #0xac]
	ldmia sp!, {r3, r4, r5, r6, r7, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindow__Load_mw_frame(FontWindow *work)
{
#ifdef NON_MATCHING
    void *compressedData = FSRequestFileSync(mwFrameArchivePath, FSREQ_AUTO_ALLOC_HEAD);

    work->archives[FONTWINDOW_ARCHIVE_MW_FRAME] = HeapAllocHead(HEAP_USER, MI_GetUncompressedSize(compressedData));
    RenderCore_CPUCopyCompressed(compressedData, work->archives[FONTWINDOW_ARCHIVE_MW_FRAME]);

    HeapFree(HEAP_USER, compressedData);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, =mwFrameArchivePath
	mov r1, #0
	bl FSRequestFileSync
	mov r4, r0
	ldr r0, [r4, #0]
	mov r0, r0, lsr #8
	bl _AllocHeadHEAP_USER
	str r0, [r5, #0xac]
	mov r1, r0
	mov r0, r4
	bl RenderCore_CPUCopyCompressed
	mov r0, r4
	bl _FreeHEAP_USER
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindow__Release(FontWindow *work)
{
#ifdef NON_MATCHING
    FontFile__Release(&work->font);
    work->fontFileData = NULL;
    work->filePath     = NULL;

    FontDMAControl__Release(&work->dmaControl);

    if (work->archives[FONTWINDOW_ARCHIVE_WIN_SIMPLE] != NULL)
    {
        HeapFree(HEAP_USER, work->archives[FONTWINDOW_ARCHIVE_WIN_SIMPLE]);
        work->archives[FONTWINDOW_ARCHIVE_WIN_SIMPLE] = NULL;
    }

    if (work->archives[FONTWINDOW_ARCHIVE_MW_FRAME] != NULL)
    {
        HeapFree(HEAP_USER, work->archives[FONTWINDOW_ARCHIVE_MW_FRAME]);
        work->archives[FONTWINDOW_ARCHIVE_MW_FRAME] = NULL;
    }

    FontWindow__Init(work);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl FontFile__Release
	mov r0, #0
	str r0, [r4, #0x8c]
	str r0, [r4, #0x90]
	add r0, r4, #0x98
	bl FontDMAControl__Release
	ldr r0, [r4, #0xa8]
	cmp r0, #0
	beq _020581C0
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4, #0xa8]
_020581C0:
	ldr r0, [r4, #0xac]
	cmp r0, #0
	beq _020581D8
	bl _FreeHEAP_USER
	mov r0, #0
	str r0, [r4, #0xac]
_020581D8:
	mov r0, r4
	bl FontWindow__Init
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

// Changes only the font, for the one of the file 'path'. NULL leaves it with none.
NONMATCH_FUNC void FontWindow__SetFontFile(FontWindow *work, const char *path, u32 mode)
{
#ifdef NON_MATCHING
    work->fontFileData = NULL;
    work->filePath     = path;

    if (path == NULL)
        FontFile__Release(&work->font);
    else
        FontFile__InitFromPath(&work->font, path, mode);
#else
    // clang-format off
	stmdb sp!, {r3, lr}
	mov r3, #0
	str r3, [r0, #0x8c]
	str r1, [r0, #0x90]
	cmp r1, #0
	bne _02058204
	bl FontFile__Release
	ldmia sp!, {r3, pc}
_02058204:
	bl FontFile__InitFromPath
	ldmia sp!, {r3, pc}
// clang-format on
#endif
}

// Releases only the font.
NONMATCH_FUNC void FontWindow__Clear(FontWindow *work)
{
#ifdef NON_MATCHING
    FontFile__Release(&work->font);

    work->fontFileData = NULL;
    work->filePath     = NULL;
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	mov r4, r0
	bl FontFile__Release
	mov r0, #0
	str r0, [r4, #0x8c]
	str r0, [r4, #0x90]
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindow__LoadWinSimple(FontWindow *work)
{
#ifdef NON_MATCHING
    if (work->archives[FONTWINDOW_ARCHIVE_WIN_SIMPLE] == NULL)
        FSRequestArchive(winSimpleArchivePath, &work->archives[FONTWINDOW_ARCHIVE_WIN_SIMPLE], TRUE);
#else
    // clang-format off
	stmdb sp!, {r3, r4, r5, lr}
	mov r5, r0
	ldr r0, [r5, #0xa8]
	cmp r0, #0
	ldmneia sp!, {r3, r4, r5, pc}
	ldr r0, =winSimpleArchivePath
	mvn r1, #0
	ldr r0, [r0, #0]
	bl FSRequestFileSync
	mov r4, r0
	ldr r0, [r4, #0]
	mov r0, r0, lsr #8
	bl _AllocHeadHEAP_USER
	str r0, [r5, #0xa8]
	mov r1, r0
	mov r0, r4
	bl RenderCore_CPUCopyCompressed
	mov r0, r4
	bl _FreeHEAP_USER
	ldmia sp!, {r3, r4, r5, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindow__SetDMA(FontWindow *work, u16 id)
{
#ifdef NON_MATCHING
    work->dmaID = id;
#else
    // clang-format off
	strh r1, [r0, #0x94]
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void FontWindow__PrepareSwapBuffer(FontWindow *work)
{
#ifdef NON_MATCHING
    FontDMAControl__PrepareSwapBuffer(&work->dmaControl);
#else
    // clang-format off
	ldr ip, =FontDMAControl__PrepareSwapBuffer
	add r0, r0, #0x98
	bx ip
// clang-format on
#endif
}

NONMATCH_FUNC void *FontWindow__GetFont(FontWindow *work)
{
#ifdef NON_MATCHING
    if (work->fontFileData == NULL && work->filePath == NULL)
        return NULL;

    return &work->font;
#else
    // clang-format off
	ldr r1, [r0, #0x8c]
	cmp r1, #0
	ldreq r1, [r0, #0x90]
	cmpeq r1, #0
	moveq r0, #0
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC FontDMAControl *FontWindow__GetDMAControl(FontWindow *work)
{
#ifdef NON_MATCHING
    return &work->dmaControl;
#else
    // clang-format off
	add r0, r0, #0x98
	bx lr
// clang-format on
#endif
}

NONMATCH_FUNC void *FontWindow__GetFileFromArchive(FontWindow *work, u32 archiveID, u32 fileID)
{
#ifdef NON_MATCHING
    return GetArchiveFile(work->archives[archiveID], fileID);
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #0x68
	add r0, r0, r1, lsl #2
	mov r4, r2
	ldr r2, [r0, #0xa8]
	cmp r2, #0
	addeq sp, sp, #0x68
	moveq r0, #0
	ldmeqia sp!, {r4, pc}
	ldr r1, =windowArchiveName
	add r0, sp, #0
	bl NNS_FndMountArchive
	cmp r0, #0
	addeq sp, sp, #0x68
	moveq r0, #0
	ldmeqia sp!, {r4, pc}
	add r0, sp, #0
	mov r1, r4
	bl NNS_FndGetArchiveFileByIndex
	mov r4, r0
	add r0, sp, #0
	bl NNS_FndUnmountArchive
	mov r0, r4
	add sp, sp, #0x68
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void *FontWindow__GetMWBackground(FontWindow *work, u32 id)
{
#ifdef NON_MATCHING
    return GetArchiveFile(work->archives[FONTWINDOW_ARCHIVE_MW_FRAME], MW_FRAME_FILE_BACKGROUND(id));
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #0x68
	ldr r2, [r0, #0xac]
	mov r4, r1
	cmp r2, #0
	addeq sp, sp, #0x68
	moveq r0, #0
	ldmeqia sp!, {r4, pc}
	ldr r1, =windowArchiveName
	add r0, sp, #0
	bl NNS_FndMountArchive
	cmp r0, #0
	addeq sp, sp, #0x68
	moveq r0, #0
	ldmeqia sp!, {r4, pc}
	mov r1, r4, lsl #1
	add r0, sp, #0
	add r1, r1, #1
	bl NNS_FndGetArchiveFileByIndex
	mov r4, r0
	add r0, sp, #0
	bl NNS_FndUnmountArchive
	mov r0, r4
	add sp, sp, #0x68
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}

NONMATCH_FUNC void *FontWindow__GetMWPaletteAnimation(FontWindow *work, u32 id)
{
#ifdef NON_MATCHING
    return GetArchiveFile(work->archives[FONTWINDOW_ARCHIVE_MW_FRAME], MW_FRAME_FILE_PALETTE_ANIMATION(id));
#else
    // clang-format off
	stmdb sp!, {r4, lr}
	sub sp, sp, #0x68
	ldr r2, [r0, #0xac]
	mov r4, r1
	cmp r2, #0
	addeq sp, sp, #0x68
	moveq r0, #0
	ldmeqia sp!, {r4, pc}
	ldr r1, =windowArchiveName
	add r0, sp, #0
	bl NNS_FndMountArchive
	cmp r0, #0
	addeq sp, sp, #0x68
	moveq r0, #0
	ldmeqia sp!, {r4, pc}
	add r0, sp, #0
	mov r1, r4, lsl #1
	bl NNS_FndGetArchiveFileByIndex
	mov r4, r0
	add r0, sp, #0
	bl NNS_FndUnmountArchive
	mov r0, r4
	add sp, sp, #0x68
	ldmia sp!, {r4, pc}
// clang-format on
#endif
}
