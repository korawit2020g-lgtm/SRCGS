#pragma once

#include <afxwin.h>
#include <shlwapi.h>
#include <functional>
#include <string>
#pragma comment(lib, "shlwapi.lib")

namespace LevelSave {
inline std::string LevelRoot(const std::string& appRoot) {
    return appRoot + "\\Data\\GLogic\\Level\\";
}

inline BOOL RelativeName(const std::string& root, const char* fullPath, char* relative) {
    return PathRelativePathToA(relative, root.c_str(), FILE_ATTRIBUTE_DIRECTORY,
        fullPath, FILE_ATTRIBUTE_NORMAL);
}

// The legacy serializer must never open the user's destination with "wb".
// It writes a sibling temporary file; failure leaves the destination untouched.
inline BOOL AtomicSave(const std::string& root, const char* requested,
    const std::function<BOOL(const char*)>& writer, std::string& error) {
    error.clear();
    if (!requested || !*requested) { error = "No level filename."; return FALSE; }
    const std::string chosen = PathIsRelativeA(requested) ? root + requested : requested;
    char target[MAX_PATH] = {}, directory[MAX_PATH] = {}, temporary[MAX_PATH] = {}, relative[MAX_PATH] = {};
    const DWORD length = GetFullPathNameA(chosen.c_str(), MAX_PATH, target, NULL);
    if (!length || length >= MAX_PATH) { error = "Level path is too long or invalid."; return FALSE; }
    strcpy_s(directory, target);
    if (!PathRemoveFileSpecA(directory) || !GetTempFileNameA(directory, "lev", 0, temporary)) {
        error = "Cannot create a temporary level file in the selected folder."; return FALSE;
    }
    BOOL committed = FALSE;
    try {
        if (!RelativeName(root, temporary, relative)) {
            error = "Save must be on the same drive as the game data.";
        } else if (!writer(relative)) {
            error = "The level serializer rejected the save.";
        } else {
            HANDLE file = CreateFileA(temporary, GENERIC_READ | GENERIC_WRITE,
                FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
            unsigned char header[132] = {};
            LARGE_INTEGER size = {};
            DWORD bytes = 0;
            const BOOL valid = file != INVALID_HANDLE_VALUE && GetFileSizeEx(file, &size)
                && size.QuadPart > sizeof(header)
                && ReadFile(file, header, sizeof(header), &bytes, NULL) && bytes == sizeof(header)
                && memcmp(header, "glmap\0", 6) == 0
                && header[128] == 0x00 && header[129] == 0x02 && header[130] == 0 && header[131] == 0
                && FlushFileBuffers(file);
            if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
            if (!valid) {
                error = "The temporary level file is empty, invalid, or could not be flushed.";
            } else if (GetFileAttributesA(target) != INVALID_FILE_ATTRIBUTES) {
                committed = ReplaceFileA(target, temporary, NULL, 0, NULL, NULL);
            } else {
                committed = MoveFileExA(temporary, target, MOVEFILE_WRITE_THROUGH);
            }
            if (valid && !committed) error = "Cannot replace the level file (locked, read-only, or access denied).";
        }
    } catch (...) {
        error = "An exception interrupted the level save.";
    }
    if (!committed) DeleteFileA(temporary);
    return committed;
}

template<class Map>
BOOL SaveMap(Map& map, const std::string& root, const char* target, std::string& error) {
    struct RestoreName {
        Map& map;
        std::string name;
        RestoreName(Map& value) : map(value), name(value.GetFileName()) {}
        ~RestoreName() { map.SetFileName(name.c_str()); }
    } restore(map);
    return AtomicSave(root, target, [&map](const char* relative) { return map.SaveFile(relative); }, error);
}

inline BOOL CommitDocument(CDocument& document, LPCTSTR path,
    const std::function<BOOL(LPCTSTR)>& writer) {
    if (!writer(path)) return FALSE;
    document.SetModifiedFlag(FALSE);
    return TRUE;
}
}
