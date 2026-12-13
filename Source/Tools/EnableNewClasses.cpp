#define NOMINMAX
#include "../SigmaCore/Compress/RccZip.h"
#include "CharacterKeys.generated.h"
#include <iostream>
#include <stdexcept>
#include <regex>
#include <set>

static void Check(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
static void Transform(gs_rcc::Bytes& data, bool encrypt) {
    Check(data.size() > 4 && (data.size()-4)%16 == 0, "Unexpected character file size");
    DWORD version; memcpy(&version, data.data(), 4);
    Check(version >= 1 && version <= CharacterVersionCount, "Unknown character encryption version");
    BCRYPT_ALG_HANDLE algorithm = NULL; BCRYPT_KEY_HANDLE key = NULL;
    Check(BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_AES_ALGORITHM, NULL, 0) >= 0, "AES unavailable");
    bool ok = BCryptSetProperty(algorithm, BCRYPT_CHAINING_MODE, (PUCHAR)BCRYPT_CHAIN_MODE_ECB,
        sizeof(BCRYPT_CHAIN_MODE_ECB), 0) >= 0;
    if (ok) ok = BCryptGenerateSymmetricKey(algorithm, &key, NULL, 0,
        (PUCHAR)CharacterKeys[version-1], CharacterKeyLengths[version-1], 0) >= 0;
    gs_rcc::SecretBytes result; result.resize(data.size()-4); ULONG written = 0;
    if (ok) ok = (encrypt ? BCryptEncrypt(key, data.data()+4, (ULONG)result.size(), NULL, NULL, 0,
        result.data(), (ULONG)result.size(), &written, 0) :
        BCryptDecrypt(key, data.data()+4, (ULONG)result.size(), NULL, NULL, 0,
        result.data(), (ULONG)result.size(), &written, 0)) >= 0 && written == result.size();
    if (key) BCryptDestroyKey(key);
    BCryptCloseAlgorithmProvider(algorithm, 0);
    Check(ok, "AES conversion failed");
    memcpy(data.data()+4, result.data(), result.size());
}
static void Patch(gs_rcc::Bytes& data) {
    Transform(data, false);
    std::string plain((char*)data.data()+4, data.size()-4);
    std::regex pattern("(^|[\\r\\n])([ \\t]*wENABLE_NEW_CLASS[ \\t]+)([0-4])(?=[ \\t\\r\\n/])");
    std::sregex_iterator begin(plain.begin(), plain.end(), pattern), end;
    Check(begin != end, "Class setting not found");
    std::smatch match = *begin; Check(++begin == end, "Duplicate class setting");
    size_t pos = 4 + match.position(3);
    std::cout << "wENABLE_NEW_CLASS " << (char)data[pos] << " -> 3; unlock levels retained\n";
    data[pos] = '3';
    Transform(data, true);
}
static gs_rcc::SecretBytes ReadFileBytes(const char* path) {
    HANDLE file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    Check(file != INVALID_HANDLE_VALUE, "Input file missing");
    gs_rcc::SecretBytes data;
    bool ok = gs_rcc::ReadDiskFile(file, data); CloseHandle(file);
    Check(ok, "Cannot read input file"); return data;
}
static void Reserve(const char* path) {
    HANDLE file = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    Check(file != INVALID_HANDLE_VALUE, "Output already exists or cannot be created"); CloseHandle(file);
}
static void Loose(const char* input, const char* output) {
    gs_rcc::SecretBytes data = ReadFileBytes(input); Patch(data); Reserve(output);
    HANDLE file = CreateFileA(output, GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    Check(file != INVALID_HANDLE_VALUE, "Cannot open output"); DWORD written = 0;
    bool ok = WriteFile(file, data.data(), (DWORD)data.size(), &written, NULL) && written == data.size();
    CloseHandle(file); Check(ok, "Cannot write output");
}
static void Archive(const char* input, const char* output) {
    unzFile source = unzOpen(input); Check(source != NULL, "Cannot open archive");
    zipFile target = NULL;
    try {
        bool protectedArchive = gs_rcc::IsProtectedArchive(source);
        Check(unzLocateFile(source, "default.charclass", 2) == UNZ_OK, "default.charclass is absent from archive");
        unz_file_info initial = {}; char initialName[MAX_PATH+1] = {};
        Check(unzGetCurrentFileInfo(source, &initial, initialName, MAX_PATH, NULL,0,NULL,0) == UNZ_OK, "Invalid entry");
        gs_rcc::SecretBytes replacement;
        Check(gs_rcc::ReadEntry(source, initialName, initial.flag, initial.uncompressed_size, protectedArchive, replacement), "Cannot read character definition");
        Patch(replacement);
        char comment[65536] = {}; Check(unzGetGlobalComment(source, comment, sizeof(comment)-1) >= 0, "Cannot read archive comment");
        Reserve(output); target = zipOpen(output, APPEND_STATUS_CREATE); Check(target != NULL, "Cannot create archive");
        std::set<std::string> names; int next = unzGoToFirstFile(source); unsigned count = 0, patched = 0;
        while (next == UNZ_OK) {
            unz_file_info original = {}; char name[MAX_PATH+1] = {};
            Check(unzGetCurrentFileInfo(source, &original, name, MAX_PATH, NULL,0,NULL,0) == UNZ_OK && original.size_filename < MAX_PATH, "Invalid archive entry");
            Check(names.insert(gs_rcc::CanonicalName(name)).second, "Duplicate entry name");
            gs_rcc::SecretBytes data;
            bool folder = name[strlen(name)-1]=='/' || name[strlen(name)-1]=='\\';
            if (!folder) Check(gs_rcc::ReadEntry(source, name, original.flag, original.uncompressed_size, protectedArchive, data), "Cannot decode archive entry");
            if (gs_rcc::CanonicalName(name)=="default.charclass") { data.assign(replacement.begin(), replacement.end()); ++patched; }
            zip_fileinfo info = {}; memcpy(&info.tmz_date, &original.tmu_date, sizeof(info.tmz_date));
            info.dosDate=original.dosDate; info.internal_fa=original.internal_fa; info.external_fa=original.external_fa;
            if (protectedArchive && !folder) Check(gs_rcc::WriteEntry(target, name, &info, data.data(), data.size()), "Cannot write protected entry");
            else {
                std::string password = gs_rcc::LegacyPassword(name, (unsigned long)data.size());
                const char* pass = (original.flag & 1) && !folder ? password.c_str() : NULL;
                uLong crc = crc32(0, data.data(), (uInt)data.size());
                Check(zipOpenNewFileInZip3(target,name,&info,NULL,0,NULL,0,NULL,folder?0:Z_DEFLATED,
                    Z_DEFAULT_COMPRESSION,0,-MAX_WBITS,DEF_MEM_LEVEL,Z_DEFAULT_STRATEGY,pass,crc)==ZIP_OK, "Cannot open output entry");
                Check(zipWriteInFileInZip(target,data.data(),(unsigned)data.size())==ZIP_OK, "Cannot write entry");
                Check(zipCloseFileInZip(target)==ZIP_OK, "Cannot finalize entry");
            }
            ++count; next=unzGoToNextFile(source);
        }
        unz_global_info global = {}; Check(unzGetGlobalInfo(source,&global)==UNZ_OK && count==global.number_entry && patched==1 && next==UNZ_END_OF_LIST_OF_FILE, "Incomplete archive");
        int closed=zipClose(target,comment); target=NULL; Check(closed==ZIP_OK,"Cannot finalize archive");
        unzClose(source); source=NULL;
        std::cout << "Saved " << count << " entries; updated one character definition\n";
    } catch (...) { if(target)zipClose(target,NULL); if(source)unzClose(source); throw; }
}
int main(int argc, char** argv) {
    try {
        Check(argc==4,"Usage: EnableNewClasses loose|archive input output (output must be new)");
        if(!strcmp(argv[1],"loose"))Loose(argv[2],argv[3]);
        else if(!strcmp(argv[1],"archive"))Archive(argv[2],argv[3]);
        else Check(false,"Unknown mode");
        return 0;
    } catch(const std::exception& e) { std::cerr << "ERROR: " << e.what() << "\n"; return 1; }
}
