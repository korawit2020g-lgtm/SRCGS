#include <windows.h>
#include <cstdio>
#include <cstring>
#include "../SigmaCore/File/Excel/LibXLCBridge.h"

int main(int argc, char** argv)
{
    if (argc != 2 || GetFileAttributesA(argv[1]) != INVALID_FILE_ATTRIBUTES) return 2;
    libxl::Book* book = xlCreateBook();
    if (!book) return 3;
    bool ok = book->setLocale("English");
    libxl::Sheet* sheet = book->insertSheet(0, "BridgeProbe");
    ok = ok && sheet && book->sheetCount() == 1;
    if (sheet)
    {
        sheet->setName("BridgeProbeRenamed");
        ok = ok && std::strcmp(sheet->name(), "BridgeProbeRenamed") == 0;
        ok = ok && sheet->writeNum(5, 1, 123.5) && sheet->writeStr(5, 2, "GS C API probe");
        ok = ok && sheet->readNum(5, 1) == 123.5;
        const char* text = sheet->readStr(5, 2);
        ok = ok && text && std::strcmp(text, "GS C API probe") == 0;
        ok = ok && sheet->lastRow() >= 6 && sheet->lastCol() >= 3;
    }
    book->setActiveSheet(0);
    ok = ok && book->save(argv[1]);
    book->release();
    book = xlCreateBook();
    ok = ok && book && book->load(argv[1]);
    if (book)
    {
        sheet = book->getSheet(0);
        const char* text = sheet ? sheet->readStr(5, 2) : NULL;
        ok = ok && sheet && sheet->readNum(5, 1) == 123.5 && text && std::strcmp(text, "GS C API probe") == 0;
        book->release();
    }
    std::printf("LibXL C API x86 round trip: %s\n", ok ? "passed" : "failed");
    return ok ? 0 : 1;
}
