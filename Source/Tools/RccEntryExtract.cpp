#define NOMINMAX
#include "../SigmaCore/Compress/RccZip.h"
#include <iostream>
#include <stdexcept>

int main(int argc, char** argv) {
    unzFile archive = NULL;
    HANDLE output = INVALID_HANDLE_VALUE;
    try {
        if (argc != 4) throw std::runtime_error("Usage: RccEntryExtract archive.rcc entry output-file");
        archive = unzOpen(argv[1]);
        if (!archive) throw std::runtime_error("Cannot open archive");
        if (unzLocateFile(archive, argv[2], 2) != UNZ_OK) throw std::runtime_error("Entry not found");
        unz_file_info info = {};
        char name[MAX_PATH + 1] = {};
        if (unzGetCurrentFileInfo(archive, &info, name, MAX_PATH, NULL, 0, NULL, 0) != UNZ_OK ||
            info.size_filename >= MAX_PATH) throw std::runtime_error("Invalid entry");
        gs_rcc::SecretBytes data;
        if (!gs_rcc::ReadEntry(archive, name, info.flag, info.uncompressed_size,
            gs_rcc::IsProtectedArchive(archive), data)) throw std::runtime_error("Cannot decode entry");
        output = CreateFileA(argv[3], GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
        if (output == INVALID_HANDLE_VALUE) throw std::runtime_error("Output exists or cannot be created");
        DWORD written = 0;
        if (!WriteFile(output, data.data(), static_cast<DWORD>(data.size()), &written, NULL) ||
            written != data.size()) throw std::runtime_error("Cannot write complete entry");
        CloseHandle(output); output = INVALID_HANDLE_VALUE;
        unzClose(archive); archive = NULL;
        std::cout << "Extracted " << name << ": " << written << " bytes\n";
        return 0;
    } catch (const std::exception& e) {
        if (output != INVALID_HANDLE_VALUE) CloseHandle(output);
        if (archive) unzClose(archive);
        std::cerr << "ERROR: " << e.what() << "\n";
        return 1;
    }
}
