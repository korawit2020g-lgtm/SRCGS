// Native tools share a client directory with legacy x86 tools. Use the real
// system x64 dbghelp without replacing the legacy tools' local 32-bit DLL.
#ifdef _WIN64
#include <windows.h>
#include <delayimp.h>
#include <string.h>

static FARPROC WINAPI GSLoadSystemDbgHelp(unsigned notification, PDelayLoadInfo info)
{
    if (notification == dliNotePreLoadLibrary && _stricmp(info->szDll, "dbghelp.dll") == 0) {
        char filename[MAX_PATH];
        UINT length = GetSystemDirectoryA(filename, MAX_PATH);
        const char suffix[] = "\\dbghelp.dll";
        if (length && length + sizeof(suffix) <= MAX_PATH) {
            memcpy(filename + length, suffix, sizeof(suffix));
            return reinterpret_cast<FARPROC>(LoadLibraryExA(filename, NULL, LOAD_LIBRARY_SEARCH_SYSTEM32));
        }
    }
    return NULL;
}

extern "C" const PfnDliHook __pfnDliNotifyHook2 = GSLoadSystemDbgHelp;
#endif
