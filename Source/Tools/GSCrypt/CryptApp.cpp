#include "CryptCore.h"
#include "Resource.h"
#include "PathInput.h"
#include <commctrl.h>
#include <commdlg.h>
#include <shlobj.h>
#include <thread>
#include <memory>
#include <iostream>
#pragma comment(lib,"comctl32.lib")
#pragma comment(lib,"comdlg32.lib")
#pragma comment(lib,"shell32.lib")
#pragma comment(lib,"ole32.lib")

using namespace gscrypt;
static bool busy = false, inplace = false;
static const UINT LogMessage = WM_APP + 1, DoneMessage = WM_APP + 2;
static std::thread worker;
static std::wstring Get(HWND window, int id) {
    HWND control = GetDlgItem(window,id);
    std::wstring value(GetWindowTextLengthW(control) + 1, 0);
    int n = GetWindowTextW(control, value.data(), (int)value.size()); value.resize(n); return value;
}
static int Selected(HWND window, int id) { return (int)SendDlgItemMessageW(window,id,CB_GETCURSEL,0,0); }
static void Add(HWND window, int id, const wchar_t* value, LPARAM data = 0) {
    LRESULT index = SendDlgItemMessageW(window,id,CB_ADDSTRING,0,(LPARAM)value);
    SendDlgItemMessageW(window,id,CB_SETITEMDATA,index,data);
}
static void LogLine(HWND window, const std::wstring& line) {
    HWND box = GetDlgItem(window,IDC_LOG);
    SendMessageW(box,EM_SETSEL,(WPARAM)-1,(LPARAM)-1);
    const std::wstring text = line + L"\r\n";
    SendMessageW(box,EM_REPLACESEL,FALSE,(LPARAM)text.c_str());
}
static Options Current(HWND window) {
    Options options;
#ifdef RCC_APP
    options.kind = Kind::RCC;
#else
    const Kind kinds[] = {Kind::Text,Kind::Stream,Kind::Ran2,Kind::XML,Kind::Texture,Kind::XFile,Kind::Animation,Kind::Effect,Kind::RCC};
    int selected = Selected(window,IDC_KIND);
    options.kind = selected >= 0 && selected < 9 ? kinds[selected] : Kind::RCC;
    options.byteType = (int)SendDlgItemMessageW(window,IDC_ENCODE,CB_GETITEMDATA,Selected(window,IDC_ENCODE),0);
    const unsigned bypass[] = {0,128,132,136};
    selected = Selected(window,IDC_BYPASS);
    options.bypass = selected >= 0 && selected < 4 ? bypass[selected] : 0;
    options.inplace = inplace;
#endif
    return options;
}
static void Update(HWND window) {
    const bool supported = Current(window).kind != Kind::Ran2;
    for (int id : {IDC_ENCRYPT,IDC_DECRYPT,IDC_COPY,IDC_PACK,IDC_SWAP,IDC_INPLACE,IDC_PICK_INPUT,IDC_PICK_OUTPUT,IDC_KIND,IDC_MODE,IDC_INPUT,IDC_OUTPUT})
        if (GetDlgItem(window,id)) EnableWindow(GetDlgItem(window,id), !busy);
    EnableWindow(GetDlgItem(window,IDC_ENCRYPT), !busy && supported);
    EnableWindow(GetDlgItem(window,IDC_DECRYPT), !busy && supported);
#ifndef RCC_APP
    const auto kind = Current(window).kind;
    EnableWindow(GetDlgItem(window,IDC_ENCODE), !busy && kind == Kind::Stream);
    EnableWindow(GetDlgItem(window,IDC_BYPASS), !busy && kind == Kind::Stream);
    std::wstring note = L"UF layout / GS formats\r\n\r\nSubfolders are preserved.\r\nExisting output files are not overwritten.\r\nEach conversion is verified.\r\n\r\n";
    if (kind == Kind::Stream) note += L"Advanced mode: choose the exact ByteCrypt type and header size used by the GS reader. Do not guess.\r\nNot all GS files use byte encryption.";
    else if (kind == Kind::Ran2) note += L"Ran2 is specific to UF/Ran2. Disabled in GS instead of producing incompatible files.";
    else if (kind == Kind::Animation || kind == Kind::Effect || kind == Kind::RCC)
        note += L"GS RCC payload mode. Names and relative paths must be kept unchanged.\r\n\r\nUse Pack RCC after Encrypt. These encoded files are for RCC, not for loose-file editing.\r\nNo UF reserialization of GS BIN/EGP.";
    else if (kind == Kind::Text) note += L"GS text cipher. NUL-free text only. For UTF-16 Lua/Luc select GS RCC Payload instead.";
    else if (kind == Kind::Texture) note += L"GS TextureTool format:\r\nDDS/TGA -> MTF\r\nMTF -> original DDS/TGA\r\nVerified by CPrivateResource.";
    else if (kind == Kind::XFile) note += L"GS TextureTool format:\r\nX -> MXF\r\nMXF -> X\r\nVerified by CPrivateResource.";
    else note += L"GS XML Gui codec. XML validity and byte-for-byte roundtrip are checked.";
    if (inplace) note += L"\r\n\r\nINPLACE SELECTED: originals are replaced only after confirmation, with a backup.";
    SetDlgItemTextW(window,IDC_NOTE,note.c_str());
#endif
}
static std::wstring BrowseFolder(HWND owner, const std::wstring& initial) {
    IFileOpenDialog* dialog = nullptr;
    HRESULT status = CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dialog));
    if (FAILED(status)) { MessageBoxW(owner,L"Folder browser is unavailable. Paste the path in the Folder Path box instead.",L"Folder Path",MB_ICONWARNING); return {}; }
    DWORD options = 0;
    status = dialog->GetOptions(&options);
    if (SUCCEEDED(status)) status = dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST | FOS_NOCHANGEDIR);
    dialog->SetTitle(L"Select folder - paste a path into the address bar (Ctrl+L)");
    IShellItem* start = nullptr;
    if (!initial.empty() && SUCCEEDED(SHCreateItemFromParsingName(initial.c_str(),nullptr,IID_PPV_ARGS(&start)))) {
        dialog->SetFolder(start); start->Release();
    }
    std::wstring result;
    if (SUCCEEDED(status) && SUCCEEDED(dialog->Show(owner))) {
        IShellItem* folder = nullptr;
        if (SUCCEEDED(dialog->GetResult(&folder))) {
            PWSTR path = nullptr;
            if (SUCCEEDED(folder->GetDisplayName(SIGDN_FILESYSPATH,&path))) { result = path; CoTaskMemFree(path); }
            folder->Release();
        }
    }
    dialog->Release(); return result;
}
struct PathChoice { std::wstring value; bool input; };
static INT_PTR CALLBACK FolderPathDialog(HWND window, UINT message, WPARAM w, LPARAM l) {
    auto choice = reinterpret_cast<PathChoice*>(GetWindowLongPtrW(window,DWLP_USER));
    if (message == WM_INITDIALOG) {
        choice = reinterpret_cast<PathChoice*>(l);
        SetWindowLongPtrW(window,DWLP_USER,l);
        SetWindowTextW(window,choice->input ? L"Input Folder Path" : L"Output Folder Path");
        SendDlgItemMessageW(window,IDC_FOLDER_PATH,EM_SETLIMITTEXT,32767,0);
        SetDlgItemTextW(window,IDC_FOLDER_PATH,choice->value.c_str());
        SetFocus(GetDlgItem(window,IDC_FOLDER_PATH));
        SendDlgItemMessageW(window,IDC_FOLDER_PATH,EM_SETSEL,0,-1); return FALSE;
    }
    if (message == WM_CLOSE) { EndDialog(window,IDCANCEL); return TRUE; }
    if (message != WM_COMMAND || !choice) return FALSE;
    if (LOWORD(w) == IDCANCEL) { EndDialog(window,IDCANCEL); return TRUE; }
    if (LOWORD(w) == IDC_BROWSE_PATH) {
        auto selected = BrowseFolder(window,TypedPath(Get(window,IDC_FOLDER_PATH)));
        if (!selected.empty()) SetDlgItemTextW(window,IDC_FOLDER_PATH,selected.c_str());
        return TRUE;
    }
    if (LOWORD(w) == IDOK) {
        try {
            auto selected = TypedPath(Get(window,IDC_FOLDER_PATH));
            if (selected.empty()) throw std::runtime_error("Type or paste a folder path first.");
            const fs::path path(selected);
            if (!path.is_absolute()) throw std::runtime_error("Use a full path, for example D:\\srcgs\\Client EP9\\Data\\Effect.");
            if (choice->input ? !fs::is_directory(path) : fs::exists(path) && !fs::is_directory(path))
                throw std::runtime_error(choice->input ? "Input must be an existing folder." : "Output path points to a file, not a folder.");
            choice->value = selected; EndDialog(window,IDOK);
        } catch (const std::exception& e) { MessageBoxW(window,Wide(e.what()).c_str(),L"Folder Path",MB_ICONWARNING); }
        return TRUE;
    }
    return FALSE;
}
static std::wstring FolderPicker(HWND owner, bool input, const std::wstring& initial) {
    PathChoice choice{TypedPath(initial),input};
    return DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(IDD_FOLDER_PATH),owner,FolderPathDialog,reinterpret_cast<LPARAM>(&choice)) == IDOK ? choice.value : L"";
}
static std::wstring FilePicker(HWND owner, bool save, bool rcc, const std::wstring& suggestion = {}) {
    wchar_t path[32768] = {};
    if (suggestion.size() < 32768) wcscpy_s(path,suggestion.c_str());
    OPENFILENAMEW info = {};
    info.lStructSize = sizeof(info); info.hwndOwner = owner; info.lpstrFile = path; info.nMaxFile = 32768;
    info.lpstrFilter = rcc ? L"RCC files (*.rcc)\0*.rcc\0\0" : L"All files\0*.*\0\0";
    info.lpstrDefExt = rcc ? L"rcc" : nullptr;
    info.Flags = OFN_EXPLORER | OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST | (save ? 0 : OFN_FILEMUSTEXIST);
    info.lpstrTitle = save ? L"Choose a NEW output file (no overwrite)" : L"Select input file";
    return (save ? GetSaveFileNameW(&info) : GetOpenFileNameW(&info)) ? path : L"";
}
static void Start(HWND window, int action) {
    if (busy) return;
    const fs::path input = TypedPath(Get(window,IDC_INPUT)), output = TypedPath(Get(window,IDC_OUTPUT));
    if (input.empty() || (output.empty() && action != IDC_PACK)) { MessageBoxW(window,L"Select Input and Output first.",L"GS Crypt",MB_ICONWARNING); return; }
    auto options = Current(window);
    bool folder = true;
#ifdef RCC_APP
    folder = Selected(window,IDC_MODE) == 1;
#endif
    fs::path destination = output;
    if (action == IDC_PACK) {
        std::error_code pathError;
        if (!fs::is_directory(input,pathError)) { MessageBoxW(window,L"Pack RCC requires an Input Folder. Select Folder Mode and a complete input folder.",L"Pack RCC",MB_ICONWARNING); return; }
        auto chosen = FilePicker(window,true,true,input.filename().wstring() + L"_new.rcc");
        if (chosen.empty()) return;
        destination = chosen;
        if (MessageBoxW(window,L"This creates a NEW RCC from the complete Input Folder.\r\nIt does not merge with an existing RCC.\r\n\r\nOriginal and already GS-encoded files are supported. All entries will be verified.\r\nContinue?",L"Pack RCC",MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    } else if (options.inplace) {
        if (MessageBoxW(window,L"INPLACE will replace original files.\r\nA separate backup folder is created and each output is verified before replacing a file.\r\n\r\nContinue?",L"FileCrypt - Inplace",MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return;
    }
    busy = true; Update(window);
    SetDlgItemTextW(window,IDC_LOG,L"");
    if (worker.joinable()) worker.join();
    worker = std::thread([=]() {
        bool ok = true;
        auto log = [window](const std::wstring& text) {
            auto line = new std::wstring(text);
            if (!PostMessageW(window,LogMessage,0,(LPARAM)line)) delete line;
        };
        try {
            if (action == IDC_PACK) Pack(input,destination,log);
            else if (action == IDC_COPY) {
                // Copy Same never changes encryption or overwrites output.
                if (folder) {
                    auto result = CopyFolder(input,destination,log);
                    ok = result.failed == 0 && result.succeeded > 0;
                } else { WriteNew(destination,Read(input)); log(L"Verified unchanged copy."); }
            } else if (folder) {
                auto result = gscrypt::Folder(input,destination,options,action == IDC_ENCRYPT,log);
                ok = result.failed == 0 && result.succeeded > 0;
            } else { File(input,destination,options,action == IDC_ENCRYPT); log(L"Converted and verified."); }
        } catch (const std::exception& e) { log(L"ERROR: " + Wide(e.what())); ok = false; }
        catch (...) { log(L"ERROR: conversion failed."); ok = false; }
        PostMessageW(window,DoneMessage,ok,0);
    });
}
static INT_PTR CALLBACK Dialog(HWND window, UINT message, WPARAM w, LPARAM l) {
    switch (message) {
    case WM_INITDIALOG:
        SendDlgItemMessageW(window,IDC_INPUT,EM_SETLIMITTEXT,32767,0);
        SendDlgItemMessageW(window,IDC_OUTPUT,EM_SETLIMITTEXT,32767,0);
        SendDlgItemMessageW(window,IDC_LOG,EM_SETLIMITTEXT,8*1024*1024,0);
#ifdef RCC_APP
        Add(window,IDC_KIND,L"RCC (GS)");
        Add(window,IDC_MODE,L"File Mode"); Add(window,IDC_MODE,L"Folder Mode");
        SendDlgItemMessageW(window,IDC_MODE,CB_SETCURSEL,1,0);
        LogLine(window,L"CryptionRCC - GS: Type/paste Input and Output paths, or click Open/Save.\r\nFolder Mode opens a Folder Path box; Browse is optional.\r\nChoose separate folders. Preserve entry filenames and subfolders.\r\nPack RCC accepts original or GS-encoded payloads; it creates and verifies a new archive.");
#else
        for (const wchar_t* name : {L"TextFiles",L"StreamFiles",L"StreamFiles(Ran2) - UF only",L"XML Gui Files",L"Texture Files",L"X Files",L"Animation Bin (GS RCC)",L"Effect EGP (GS RCC)",L"GS RCC Payload"}) Add(window,IDC_KIND,name);
        for (int i = 1; i < EMBYTECRYPT_SIZE; ++i) if (i != EMBYTECRYPT_RAN2) Add(window,IDC_ENCODE,Wide(BYTECRYPT::strCrypt[i]).c_str(),i);
        for (const wchar_t* name : {L"No Bypass",L"Bypass 128 Bytes",L"Bypass 132 Bytes",L"Bypass 136 Bytes"}) Add(window,IDC_BYPASS,name);
        SendDlgItemMessageW(window,IDC_ENCODE,CB_SETCURSEL,0,0);
        SendDlgItemMessageW(window,IDC_BYPASS,CB_SETCURSEL,0,0);
        LogLine(window,L"FileCrypt - GS: UF layout with GS codecs. Select File Type, Input Folder, Output Folder, then Encrypt/Decrypt.");
#endif
        SendDlgItemMessageW(window,IDC_KIND,CB_SETCURSEL,0,0); Update(window); return TRUE;
    case LogMessage: { std::unique_ptr<std::wstring> line((std::wstring*)l); LogLine(window,*line); return TRUE; }
    case DoneMessage:
        if (worker.joinable()) worker.join();
        busy = false; Update(window);
        MessageBoxW(window,w ? L"Completed and verified. See the log for outputs and skipped files." : L"Not all files were converted. Read the FAIL/ERROR lines. Existing outputs and originals were not overwritten (except confirmed Inplace).",L"GS Crypt",MB_OK | (w ? MB_ICONINFORMATION : MB_ICONWARNING)); return TRUE;
    case WM_CLOSE:
        if (busy) { MessageBoxW(window,L"Conversion is running. Wait for completion before closing.",L"GS Crypt",MB_ICONINFORMATION); return TRUE; }
        EndDialog(window,0); return TRUE;
    case WM_COMMAND: {
        int id = LOWORD(w);
        if ((id == IDC_INPUT || id == IDC_OUTPUT) && HIWORD(w) == EN_CHANGE) {
            if (!busy && inplace && TypedPath(Get(window,IDC_INPUT)) != TypedPath(Get(window,IDC_OUTPUT))) { inplace = false; Update(window); }
            return TRUE;
        }
        if (HIWORD(w) == CBN_SELCHANGE) { Update(window); return TRUE; }
        if (id == IDCANCEL) { SendMessageW(window,WM_CLOSE,0,0); return TRUE; }
        if (busy) return TRUE;
        if (id == IDC_PICK_INPUT || id == IDC_PICK_OUTPUT) {
            bool folder = true;
#ifdef RCC_APP
            folder = Selected(window,IDC_MODE) == 1;
#endif
            std::wstring selected = folder ? FolderPicker(window,id == IDC_PICK_INPUT,Get(window,id == IDC_PICK_INPUT ? IDC_INPUT : IDC_OUTPUT)) : FilePicker(window,id == IDC_PICK_OUTPUT,false, id == IDC_PICK_OUTPUT ? fs::path(TypedPath(Get(window,IDC_INPUT))).filename().wstring() : L"");
            if (!selected.empty()) { SetDlgItemTextW(window,id == IDC_PICK_INPUT ? IDC_INPUT : IDC_OUTPUT,selected.c_str()); inplace = false; Update(window); }
            return TRUE;
        }
        if (id == IDC_SWAP) { auto in = Get(window,IDC_INPUT), out = Get(window,IDC_OUTPUT); SetDlgItemTextW(window,IDC_INPUT,out.c_str()); SetDlgItemTextW(window,IDC_OUTPUT,in.c_str()); return TRUE; }
        if (id == IDC_INPLACE) { inplace = !inplace; if (inplace) SetDlgItemTextW(window,IDC_OUTPUT,Get(window,IDC_INPUT).c_str()); Update(window); return TRUE; }
        if (id == IDC_ENCRYPT || id == IDC_DECRYPT || id == IDC_COPY || id == IDC_PACK) {
            try { Start(window,id); }
            catch (const std::exception& e) { busy = false; Update(window); MessageBoxW(window,Wide(e.what()).c_str(),L"GS Crypt",MB_ICONWARNING); }
            return TRUE;
        }
        break;
    }
    }
    return FALSE;
}
static int CommandLine(int argc, wchar_t** argv) {
    auto log = [](const std::wstring& text) { std::cout << Utf8(text) << "\n"; };
    try {
        std::wstring command = argv[1];
        if (command == L"--selftest" && argc == 4) return SelfTest(argv[2],argv[3]);
        if (command == L"--pack" && argc == 4) { Pack(argv[2],argv[3],log); return 0; }
        if (command == L"--verify" && argc == 4) { Verify(argv[2],argv[3]); log(L"RCC verified."); return 0; }
        if (argc >= 5 && (command == L"--encrypt-folder" || command == L"--decrypt-folder" || command == L"--encrypt-file" || command == L"--decrypt-file")) {
            Options options;
            int kind = _wtoi(argv[2]);
            if (kind < 0 || kind > 8) throw std::runtime_error("Kind must be 0..8");
            options.kind = (Kind)kind;
            if (argc >= 6) options.byteType = _wtoi(argv[5]);
            if (argc >= 7) options.bypass = _wtoi(argv[6]);
            bool encrypt = command.find(L"encrypt") != std::wstring::npos;
            if (command.find(L"folder") != std::wstring::npos) {
                auto result = gscrypt::Folder(argv[3],argv[4],options,encrypt,log);
                return result.failed || !result.succeeded ? 1 : 0;
            }
            File(argv[3],argv[4],options,encrypt); log(L"Converted and verified."); return 0;
        }
        log(L"Usage: --pack INPUT_FOLDER NEW_RCC | --verify INPUT_FOLDER RCC | --encrypt-folder/--decrypt-folder KIND INPUT OUTPUT [BYTE_TYPE BYPASS] | --selftest DATA SANDBOX");
        return 2;
    } catch (const std::exception& e) { std::cerr << "ERROR: " << e.what() << "\n"; return 1; }
}
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR, int) {
    if (!AfxWinInit(instance,nullptr,GetCommandLineA(),0)) return 3;
    CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    int count = 0; wchar_t** args = CommandLineToArgvW(GetCommandLineW(),&count);
    if (count > 1) {
        int result = CommandLine(count,args);
        LocalFree(args); CoUninitialize(); return result;
    }
    LocalFree(args);
    INITCOMMONCONTROLSEX init = {sizeof(init),ICC_STANDARD_CLASSES}; InitCommonControlsEx(&init);
#ifdef RCC_APP
    DialogBoxParamW(instance,MAKEINTRESOURCEW(IDD_RCC),nullptr,Dialog,0);
#else
    DialogBoxParamW(instance,MAKEINTRESOURCEW(IDD_FILECRYPT),nullptr,Dialog,0);
#endif
    CoUninitialize(); return 0;
}
