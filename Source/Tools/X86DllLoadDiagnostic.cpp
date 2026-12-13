#include <windows.h>
#include <cstdio>

int wmain(int argc, wchar_t** argv)
{
    if (argc != 3) return 2;
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX);
    ACTCTXW context = {sizeof(context)};
    context.dwFlags = ACTCTX_FLAG_RESOURCE_NAME_VALID;
    context.lpSource = argv[1];
    context.lpResourceName = MAKEINTRESOURCEW(1);
    HANDLE activation = CreateActCtxW(&context);
    ULONG_PTR cookie = 0;
    if (activation != INVALID_HANDLE_VALUE) ActivateActCtx(activation, &cookie);
    HMODULE module = LoadLibraryExW(argv[2], NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
    DWORD error = module ? 0 : GetLastError();
    std::printf("x86_dll_load=%s error=%lu\n", module ? "success" : "failed", (unsigned long)error);
    if (module) FreeLibrary(module);
    if (cookie) DeactivateActCtx(0, cookie);
    if (activation != INVALID_HANDLE_VALUE) ReleaseActCtx(activation);
    return module ? 0 : 1;
}
