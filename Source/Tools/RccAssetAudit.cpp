#define NOMINMAX
#include "../SigmaCore/Compress/RccZip.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

// Internal read-only archive audit. Extracts to a newly created audit directory.
// Archive names never become output paths; secret material is not logged.
int main(int argc, char** argv) {
    unzFile archive = NULL;
    try {
        if (argc != 3) throw std::runtime_error("Usage: RccAssetAudit archive output-directory");
        if (!CreateDirectoryA(argv[2], NULL)) throw std::runtime_error("Output directory exists or cannot be created");
        archive = unzOpen(argv[1]);
        if (!archive) throw std::runtime_error("Cannot open archive");
        std::ofstream index(std::string(argv[2]) + "\\index.tsv");
        bool protectedArchive = gs_rcc::IsProtectedArchive(archive);
        unsigned count = 0;
        for (int status = unzGoToFirstFile(archive); status == UNZ_OK; status = unzGoToNextFile(archive)) {
            unz_file_info info = {};
            char name[MAX_PATH + 1] = {};
            if (unzGetCurrentFileInfo(archive, &info, name, MAX_PATH, NULL, 0, NULL, 0) != UNZ_OK || info.size_filename >= MAX_PATH)
                throw std::runtime_error("Invalid entry");
            if (!info.uncompressed_size) continue;
            gs_rcc::SecretBytes data;
            if (!gs_rcc::ReadEntry(archive, name, info.flag, info.uncompressed_size, protectedArchive, data))
                throw std::runtime_error("Cannot decode entry");
            std::ostringstream leaf; leaf << count++ << ".bin";
            std::ofstream output(std::string(argv[2]) + "\\" + leaf.str(), std::ios::binary);
            output.write(reinterpret_cast<const char*>(data.data()), data.size());
            if (!output) throw std::runtime_error("Cannot write entry");
            index << leaf.str() << '\t' << name << '\t' << data.size() << '\n';
        }
        unzClose(archive); archive = NULL;
        std::cout << "Audited " << count << " entries\n";
        return 0;
    } catch (const std::exception& e) {
        if (archive) unzClose(archive);
        std::cerr << "ERROR: " << e.what() << '\n';
        return 1;
    }
}
