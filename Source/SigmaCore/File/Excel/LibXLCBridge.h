#pragma once

// The supplied x86 LibXL 3.3.1 runtime exports these C functions. Using its
// handles avoids the incompatible 3.9.2 C++ virtual interface. No replacement
// spreadsheet implementation or license behavior is introduced here.
#include <map>

extern "C" {
__declspec(dllimport) void* __cdecl xlCreateBookCA();
__declspec(dllimport) int __cdecl xlBookLoadA(void*, const char*);
__declspec(dllimport) int __cdecl xlBookSaveA(void*, const char*);
__declspec(dllimport) void* __cdecl xlBookGetSheetA(void*, int);
__declspec(dllimport) void* __cdecl xlBookInsertSheetA(void*, int, const char*, void*);
__declspec(dllimport) int __cdecl xlBookSheetCountA(void*);
__declspec(dllimport) void __cdecl xlBookSetActiveSheetA(void*, int);
__declspec(dllimport) void __cdecl xlBookSetKeyA(void*, const char*, const char*);
__declspec(dllimport) int __cdecl xlBookSetLocaleA(void*, const char*);
__declspec(dllimport) const char* __cdecl xlBookErrorMessageA(void*);
__declspec(dllimport) void __cdecl xlBookReleaseA(void*);
__declspec(dllimport) const char* __cdecl xlSheetReadStrA(void*, int, int, void**);
__declspec(dllimport) double __cdecl xlSheetReadNumA(void*, int, int, void**);
__declspec(dllimport) int __cdecl xlSheetWriteStrA(void*, int, int, const char*, void*);
__declspec(dllimport) int __cdecl xlSheetWriteNumA(void*, int, int, double, void*);
__declspec(dllimport) const char* __cdecl xlSheetNameA(void*);
__declspec(dllimport) void __cdecl xlSheetSetNameA(void*, const char*);
__declspec(dllimport) int __cdecl xlSheetLastRowA(void*);
__declspec(dllimport) int __cdecl xlSheetLastColA(void*);
}

namespace libxl
{
    class Sheet
    {
        void* m_handle;
    public:
        explicit Sheet(void* handle) : m_handle(handle) {}
        const char* readStr(int row, int col) const { return xlSheetReadStrA(m_handle, row, col, NULL); }
        double readNum(int row, int col) const { return xlSheetReadNumA(m_handle, row, col, NULL); }
        bool writeStr(int row, int col, const char* value) { return xlSheetWriteStrA(m_handle, row, col, value, NULL) != 0; }
        bool writeNum(int row, int col, double value) { return xlSheetWriteNumA(m_handle, row, col, value, NULL) != 0; }
        const char* name() const { return xlSheetNameA(m_handle); }
        void setName(const char* name) { xlSheetSetNameA(m_handle, name); }
        int lastRow() const { return xlSheetLastRowA(m_handle); }
        int lastCol() const { return xlSheetLastColA(m_handle); }
    };

    class Book
    {
        void* m_handle;
        std::map<void*, Sheet*> m_sheets;
        Book(const Book&);
        Book& operator=(const Book&);
        void clearSheets()
        {
            for (std::map<void*, Sheet*>::iterator i = m_sheets.begin(); i != m_sheets.end(); ++i)
                delete i->second;
            m_sheets.clear();
        }
        Sheet* wrap(void* handle)
        {
            if (!handle) return NULL;
            Sheet*& sheet = m_sheets[handle];
            if (!sheet) sheet = new Sheet(handle);
            return sheet;
        }
        ~Book() { clearSheets(); xlBookReleaseA(m_handle); }
    public:
        explicit Book(void* handle) : m_handle(handle) {}
        bool load(const char* file) { clearSheets(); return xlBookLoadA(m_handle, file) != 0; }
        bool save(const char* file) { return xlBookSaveA(m_handle, file) != 0; }
        Sheet* getSheet(int index) { return wrap(xlBookGetSheetA(m_handle, index)); }
        Sheet* insertSheet(int index, const char* name) { return wrap(xlBookInsertSheetA(m_handle, index, name, NULL)); }
        int sheetCount() const { return xlBookSheetCountA(m_handle); }
        void setActiveSheet(int index) { xlBookSetActiveSheetA(m_handle, index); }
        void setKey(const char* name, const char* key) { xlBookSetKeyA(m_handle, name, key); }
        bool setLocale(const char* locale) { return xlBookSetLocaleA(m_handle, locale) != 0; }
        const char* errorMessage() const { return xlBookErrorMessageA(m_handle); }
        void release() { delete this; }
    };
}

inline libxl::Book* xlCreateBook()
{
    void* handle = xlCreateBookCA();
    return handle ? new libxl::Book(handle) : NULL;
}
