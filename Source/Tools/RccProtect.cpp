#define NOMINMAX
#include "../SigmaCore/Compress/RccZip.h"
#include <iostream>
#include <set>
#include <stdexcept>

namespace {
struct Archive {
    unzFile handle;
    explicit Archive(const char* path) : handle(unzOpen(path)) {
        if (!handle) throw std::runtime_error("Cannot open input archive");
    }
    ~Archive() { unzClose(handle); }
};
struct Entry {
    unz_file_info info;
    char name[MAX_PATH + 1];
    gs_rcc::SecretBytes data;
    bool folder;
    void Load(unzFile archive) {
        ZeroMemory(&info, sizeof(info)); ZeroMemory(name, sizeof(name));
        if (unzGetCurrentFileInfo(archive, &info, name, MAX_PATH, NULL, 0, NULL, 0) != UNZ_OK ||
            !info.size_filename || info.size_filename >= MAX_PATH) throw std::runtime_error("Invalid entry name");
        const size_t length = strlen(name);
        folder = name[length - 1] == '/' || name[length - 1] == '\\' ||
            ((info.external_fa & FILE_ATTRIBUTE_DIRECTORY) && !info.uncompressed_size);
        if (!folder && !gs_rcc::ReadEntry(archive, name, info.flag, info.uncompressed_size,
            gs_rcc::IsProtectedArchive(archive), data)) throw std::runtime_error(std::string("Read/authentication failed: ") + name);
        if (folder && info.uncompressed_size) throw std::runtime_error("Directory contains unexpected data");
    }
};
unsigned long Count(unzFile archive) {
    unz_global_info info;
    if (unzGetGlobalInfo(archive, &info) != UNZ_OK) throw std::runtime_error("Bad ZIP directory");
    return info.number_entry;
}
void DifferentPaths(const char* a, const char* b) {
    char x[32768], y[32768];
    DWORD nx = GetFullPathNameA(a, sizeof(x), x, NULL), ny = GetFullPathNameA(b, sizeof(y), y, NULL);
    if (!nx || nx >= sizeof(x) || !ny || ny >= sizeof(y) || !_stricmp(x,y))
        throw std::runtime_error("Input and output paths must be different");
}
void Migrate(const char* input, const char* output) {
    DifferentPaths(input, output);
    Archive source(input);
    HANDLE reserved = CreateFileA(output, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (reserved == INVALID_HANDLE_VALUE) throw std::runtime_error("Output exists or cannot be created; originals are never overwritten");
    CloseHandle(reserved);
    zipFile target = zipOpen(output, APPEND_STATUS_CREATE);
    if (!target) throw std::runtime_error("Cannot create output ZIP");
    unsigned long count = 0;
    try {
        std::set<std::string> names;
        int next = unzGoToFirstFile(source.handle);
        while (next == UNZ_OK) {
            Entry entry; entry.Load(source.handle);
            if (!names.insert(gs_rcc::CanonicalName(entry.name)).second) throw std::runtime_error("Duplicate normalized entry name");
            zip_fileinfo info = {};
            memcpy(&info.tmz_date, &entry.info.tmu_date, sizeof(info.tmz_date));
            info.dosDate = entry.info.dosDate;
            info.internal_fa = entry.info.internal_fa; info.external_fa = entry.info.external_fa;
            bool ok;
            if (entry.folder) {
                std::string name(entry.name);
                if (name.back() != '/' && name.back() != '\\') name += '\\';
                ok = zipOpenNewFileInZip(target, name.c_str(), &info, NULL, 0, NULL, 0, NULL, 0, 0) == ZIP_OK;
                if (ok) ok = zipCloseFileInZip(target) == ZIP_OK;
            } else ok = gs_rcc::WriteEntry(target, entry.name, &info, entry.data.data(), entry.data.size());
            if (!ok) throw std::runtime_error("Cannot write authenticated entry");
            ++count;
            next = unzGoToNextFile(source.handle);
        }
        if (next != UNZ_END_OF_LIST_OF_FILE || count != Count(source.handle)) throw std::runtime_error("Incomplete ZIP directory");
    } catch (...) { zipClose(target, NULL); throw; }
    if (zipClose(target, gs_rcc::ArchiveComment) != ZIP_OK) throw std::runtime_error("Cannot finalize protected archive");
    std::cout << "Protected " << count << " entries\n";
}
void Verify(const char* original, const char* protectedPath) {
    DifferentPaths(original, protectedPath);
    Archive source(original), target(protectedPath);
    if (!gs_rcc::IsProtectedArchive(target.handle) || Count(source.handle) != Count(target.handle))
        throw std::runtime_error("Protected marker or entry count differs");
    int left = unzGoToFirstFile(source.handle), right = unzGoToFirstFile(target.handle);
    unsigned long count = 0, checks = 0;
    unsigned long long total = 0;
    while (left == UNZ_OK && right == UNZ_OK) {
        Entry a,b; a.Load(source.handle); b.Load(target.handle);
        if (strcmp(a.name,b.name) || a.folder != b.folder || a.data != b.data ||
            a.info.external_fa != b.info.external_fa || a.info.dosDate != b.info.dosDate)
            throw std::runtime_error("Original/protected payload or metadata differs");
        if (!b.folder) {
            gs_rcc::SecretBytes raw, decoded;
            if (!gs_rcc::ReadRawEntry(target.handle, b.info.uncompressed_size, NULL, raw))
                throw std::runtime_error("Cannot reread protected entry");
            if (checks < 3) {
                raw[48] ^= 1;
                if (gs_rcc::Decode(raw.data(), raw.size(), b.name, decoded)) throw std::runtime_error("Modified authentication tag accepted");
                raw[48] ^= 1;
                if (gs_rcc::Decode(raw.data(), raw.size(), (std::string(b.name)+".wrong").c_str(), decoded))
                    throw std::runtime_error("Renamed entry accepted");
                raw[36] ^= 1;
                if (gs_rcc::Decode(raw.data(), raw.size(), b.name, decoded)) throw std::runtime_error("Modified nonce accepted");
                ++checks;
            }
        }
        total += a.data.size(); ++count;
        left = unzGoToNextFile(source.handle); right = unzGoToNextFile(target.handle);
    }
    if (left != UNZ_END_OF_LIST_OF_FILE || right != UNZ_END_OF_LIST_OF_FILE || count != Count(source.handle))
        throw std::runtime_error("Incomplete comparison");
    std::cout << "Verified " << count << " entries, " << total << " original bytes; authentication checks " << checks << "\n";
}
}
int main(int argc, char** argv) {
    try {
        if (argc != 4) throw std::runtime_error("Usage: RccProtect migrate|verify original.rcc protected.rcc");
        if (!strcmp(argv[1], "migrate")) Migrate(argv[2],argv[3]);
        else if (!strcmp(argv[1], "verify")) Verify(argv[2],argv[3]);
        else throw std::runtime_error("Unknown command");
        return 0;
    } catch (const std::exception& error) { std::cerr << "ERROR: " << error.what() << "\n"; return 1; }
}
