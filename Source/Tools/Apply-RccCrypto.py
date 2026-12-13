from pathlib import Path
root = Path(__file__).resolve().parents[1]
def read(name): return (root/name).read_bytes().decode('latin1').replace('\r\n','\n')
def write(name, text): (root/name).write_bytes(text.replace('\n','\r\n').encode('latin1'))
def replace_function(text, start, end, replacement):
    a = text.index(start); b = text.index(end, a)
    return text[:a] + replacement + '\n\n' + text[b:]

name = 'SigmaCore/Compress/ZipMan.cpp'
s = read(name).replace('#include "./ZipMan.h"', '#include "./ZipMan.h"\n#include "RccZip.h"')
s = replace_function(s, 'UINT ZipMan::UnzipToMemory(', 'const ZipMan::VECTOR_FILE_NAME*', '''UINT ZipMan::UnzipToMemory(const std::string& ZipFileName, const std::string& FileName, PBYTE& cBuffer)
{
    cBuffer = NULL;
    lockOn();
    MAP_ZIP_ITER iter = m_ZipData.find(ZipFileName);
    if (iter == m_ZipData.end()) { lockOff(); return 0; }
    unzFile archive = iter->second;
    std::string fullName = ZipFileName + FileName;
    ZIP_POS_INFO info;
    if (!GOTOFILEPOS(archive, fullName, info)) { lockOff(); return 0; }
    gs_rcc::SecretBytes payload;
    UINT size = UINT_MAX;
    try {
        if (gs_rcc::ReadEntry(archive, info.FileInfo.szFileName, info.FileInfo.dwFlags,
            info.FileInfo.dwUncompressedSize, gs_rcc::IsProtectedArchive(archive), payload)) {
            cBuffer = new BYTE[payload.size() + 1];
            if (!payload.empty()) memcpy(cBuffer, payload.data(), payload.size());
            cBuffer[payload.size()] = 0;
            size = static_cast<UINT>(payload.size());
        }
    } catch (...) { size = UINT_MAX; }
    if (size == UINT_MAX) {
        SAFE_DELETE_ARRAY(cBuffer);
        sc::writeLogError("RCC payload authentication/read failed: " + ZipFileName + " / " + FileName);
    }
    lockOff();
    return size;
}''')
write(name,s)

name = 'SigmaCore/Compress/Unzipper.cpp'
s = read(name).replace('#include "./Unzipper.h"', '#include "./Unzipper.h"\n#include "RccZip.h"')
s = replace_function(s, 'UINT CUnzipper::UnzipToMemory(', 'BOOL CUnzipper::IsEncrypted(', '''UINT CUnzipper::UnzipToMemory(const std::string& ZipFileName, const std::string& FileName, PBYTE& cBuffer)
{
    cBuffer = NULL;
    if (!OpenZip(ZipFileName.c_str()) || !GetFileCount()) return 0;
    std::string fullName = ZipFileName + FileName;
    if (!GOTOFILEPOS(fullName)) return 0;
    UZ_FileInfo info;
    if (!GetFileInfo(info)) return UINT_MAX;
    gs_rcc::SecretBytes payload;
    try {
        if (!gs_rcc::ReadEntry(m_uzFile, info.szFileName, info.dwFlags, info.dwUncompressedSize,
            gs_rcc::IsProtectedArchive(m_uzFile), payload)) return UINT_MAX;
        cBuffer = new BYTE[payload.size() + 1];
        if (!payload.empty()) memcpy(cBuffer, payload.data(), payload.size());
        cBuffer[payload.size()] = 0;
        return static_cast<UINT>(payload.size());
    } catch (...) { SAFE_DELETE_ARRAY(cBuffer); return UINT_MAX; }
}''')
a=s.index('BOOL CUnzipper::UnzipFile(LPCTSTR szFolder, BOOL bIgnoreFilePath)')
b=s.index('BOOL CUnzipper::GotoFile(int nFile)',a)
f=s[a:b]
f=f.replace('GetFileInfo(info);','if (!GetFileInfo(info)) return FALSE;',1)
f=f.replace("\t// build the output filename", '''    // Authenticate before creating/truncating any output; keep the stored name for AAD.
    gs_rcc::SecretBytes payload;
    try {
        if (!gs_rcc::ReadEntry(m_uzFile, info.szFileName, info.dwFlags, info.dwUncompressedSize,
            gs_rcc::IsProtectedArchive(m_uzFile), payload)) return FALSE;
    } catch (...) { return FALSE; }

\t// build the output filename''',1)
x=f.index('\tif (unzOpenCurrentFile(m_uzFile)'); y=f.index('\tif (nRet == UNZ_OK)',x)
f=f[:x]+'''    DWORD written = 0;
    int nRet = (::WriteFile(hOutputFile, payload.empty() ? "" : reinterpret_cast<const char*>(payload.data()),
        static_cast<DWORD>(payload.size()), &written, NULL) && written == payload.size()) ? UNZ_OK : UNZ_ERRNO;
    CloseHandle(hOutputFile);

'''+f[y:]
s=s[:a]+f+s[b:]
write(name,s)

name='SigmaCore/Compress/Zipper.h'
s=read(name).replace('\tvoid* m_uzFile;', '\tvoid* m_uzFile;\n\tbool m_secureRcc;')
write(name,s)
name='SigmaCore/Compress/Zipper.cpp'
s=read(name).replace('#include "Zipper.h"','#include "Zipper.h"\n#include "RccZip.h"')
s=s.replace(': m_uzFile(0)', ': m_uzFile(0), m_secureRcc(false)',1)
s=s.replace('zipClose(m_uzFile, NULL) : ZIP_OK','zipClose(m_uzFile, m_secureRcc ? gs_rcc::ArchiveComment : NULL) : ZIP_OK',1)
s=s.replace('\tm_uzFile = NULL;','\tm_uzFile = NULL;\n\tm_secureRcc = false;',1)
branch='''    if (m_secureRcc) {
        gs_rcc::SecretBytes payload;
        bool ok = false;
        try {
            ok = gs_rcc::ReadDiskFile(hInputFile, payload) &&
                gs_rcc::WriteEntry(m_uzFile, szFileName, &zfi, payload.data(), payload.size());
        } catch (...) { ok = false; }
        CloseHandle(hInputFile);
        if (ok) { ++m_info.nFileCount; m_info.dwUncompressedSize += static_cast<DWORD>(payload.size()); }
        return ok;
    }

'''
s=s.replace('\tint nRet = zipOpenNewFileInZip3(m_uzFile,',branch+'\tint nRet = zipOpenNewFileInZip3(m_uzFile,',1)
a=s.index('bool CZipper::AddFileToZip(LPCTSTR szFilePath, LPCTSTR szRelFolderPath)')
b=s.index('bool CZipper::AddFileToZip(const BYTE*',a)
f=s[a:b].replace('\tint nRet = zipOpenNewFileInZip(m_uzFile,',branch+'\tint nRet = zipOpenNewFileInZip(m_uzFile,',1)
s=s[:a]+f+s[b:]
a=s.index('bool CZipper::AddFileToZip(const BYTE*'); b=s.index('bool CZipper::AddFolderToZip(',a)
f=s[a:b].replace('\tif (!m_uzFile)','\tif (!m_uzFile || nSize < 0 || (!pFileContents && nSize))',1)
f=f.replace('\tint nRet = zipOpenNewFileInZip(m_uzFile,', '''    if (m_secureRcc) {
        bool ok = false;
        try { ok = gs_rcc::WriteEntry(m_uzFile, szFilePath, &zfi, pFileContents, static_cast<size_t>(nSize)); }
        catch (...) { ok = false; }
        if (ok) { ++m_info.nFileCount; m_info.dwUncompressedSize += nSize; }
        return ok;
    }

\tint nRet = zipOpenNewFileInZip(m_uzFile,''',1)
s=s[:a]+f+s[b:]
s=s.replace('\tm_uzFile = zipOpen(szFullPath,', '''    m_secureRcc = gs_rcc::IsRccPath(szFullPath);
    if (m_secureRcc && bAppend) {
        unzFile existing = unzOpen(szFullPath);
        bool compatible = existing && gs_rcc::IsProtectedArchive(existing);
        if (existing) unzClose(existing);
        if (!compatible) { m_secureRcc = false; return false; }
    }

\tm_uzFile = zipOpen(szFullPath,''',1)
# Directory entries are not encrypted, and must carry a directory path suffix.
s=s.replace('\tif (lstrlen(szFolderName))\n\t{', '\tif (lstrlen(szFolderName))\n\t{\n\t\tif (m_secureRcc) StringCchCat(szFolderName, MAX_PATH, "\\\\");',1)
# The legacy path helper must also tolerate an empty root/name.
s=s.replace('while (isspace(szPath[nEnd]))','while (nEnd >= 0 && isspace(static_cast<unsigned char>(szPath[nEnd])))',1)
s=s.replace("while (szPath[nEnd] == '\\\\')", "while (nEnd >= 0 && szPath[nEnd] == '\\\\')",1)
write(name,s)
print('Updated shared RCC readers and writers (4 files).')
