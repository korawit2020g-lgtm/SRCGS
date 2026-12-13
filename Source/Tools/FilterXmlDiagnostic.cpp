// Read the actual game ZIP/string/XML classes without creating a game window.
#include "../SigmaCore/stdafx.h"
#include <vector>
#include <malloc.h>
#include "../SigmaCore/Compress/ZipMan.h"
#include "../SigmaCore/File/StringMemory.h"
#include "../SigmaCore/Xml/2.5.2/tinyxml.h"
#include "../SigmaCore/String/StringUtil.h"

CWinApp diagnosticApplication;

class InspectedString : public sc::CStringMemory {
public:
    UINT Length() const { return m_nBufSize; }
};

int main(int argc, char** argv)
{
    printf("Native ZIP/XML diagnostic starting\n"); fflush(stdout);
    if (!AfxWinInit(GetModuleHandle(NULL), NULL, GetCommandLine(), 0)) return 5;
    if (argc != 2) return 2;
    if (!ZipMan::GetInstance().LOADFILE_RCC(argv[1])) return 3;
    int failed = 0;
    const char* files[] = { "Filter_Chat.xml", "Filter_Name.xml" };
    for (int index = 0; index < 2; ++index) {
        InspectedString memory;
        if (!memory.Open(argv[1], files[index], FALSE, FALSE)) return 4;
        const char* text = reinterpret_cast<const char*>(memory.GetText());
        size_t length = memory.Length();
        size_t allocated = _msize(memory.GetText());
        bool terminated = allocated > length && text[length] == 0;
        // Use a bounded copy for diagnosis even when the original buffer is unsafe.
        std::string bounded(text, length);
        TIXMLOLD::TiXmlDocument document;
        bool valid = document.LoadString(bounded.c_str());
        bool pipeline = false;
        if (terminated) {
            std::wstring wide = sc::string::multiToWide(text, -1, CP_UTF8);
            std::string utf8 = sc::string::wideToMulti(wide.c_str(), -1, CP_UTF8);
            pipeline = utf8 == bounded && document.LoadString(utf8.c_str());
        }
        printf("%s: size=%llu allocated=%llu terminated=%d xml=%d utf8_pipeline=%d error=%s row=%d col=%d\n",
               files[index], static_cast<unsigned long long>(length),
               static_cast<unsigned long long>(allocated), terminated, valid, pipeline,
               document.ErrorDesc(), document.ErrorRow(), document.ErrorCol());
        if (!valid || !terminated || !pipeline) failed = 1;
    }
    return failed;
}
