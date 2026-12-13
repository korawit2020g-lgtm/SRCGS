"""Small byte-preserving compiler compatibility patches, with in-tree backups."""
from pathlib import Path
import hashlib
import json
import stat

ROOT = Path(__file__).resolve().parents[1]
BACKUP = ROOT / "Tools/Backups/20261004-compiler-compatibility"
MANIFEST = []


def patch(relative, transform):
    path = ROOT / relative
    original = path.read_bytes()
    bom = original[:2] if original[:2] in {b'\xff\xfe', b'\xfe\xff'} else b''
    encoding = ('utf-16-le' if bom == b'\xff\xfe' else 'utf-16-be') if bom else 'latin1'
    text = original[len(bom):].decode(encoding)
    changed = transform(text)
    if text == changed:
        raise ValueError("Patch did not change " + relative)
    encoded = bom + changed.encode(encoding)
    backup = BACKUP / relative
    if backup.exists():
        raise FileExistsError("Backup already exists: " + str(backup))
    backup.parent.mkdir(parents=True, exist_ok=True)
    backup.write_bytes(original)
    # Some supplied SDK sources carry the Windows read-only attribute.
    # Keep the original bytes first, then permit the requested source update.
    path.chmod(path.stat().st_mode | stat.S_IWRITE)
    path.write_bytes(encoded)
    MANIFEST.append({"file": relative, "before": hashlib.sha256(original).hexdigest(),
                     "after": hashlib.sha256(encoded).hexdigest(), "backup": str(backup.relative_to(ROOT))})


def replace(text, old, new):
    old = old.replace("\n", "\r\n") if "\r\n" in text else old
    new = new.replace("\n", "\r\n") if "\r\n" in text else new
    if text.count(old) != 1:
        raise ValueError(f"Expected one occurrence: {old[:90]!r}")
    return text.replace(old, new)


def system_info(text):
    text = replace(text, "#ifdef WIN64\n    return GetTickCount();",
                   "#ifdef _M_X64\n    return static_cast<DWORD>(__rdtsc());")
    begin = text.index("DWORD CSystemInfo::DetermineTimeStamp(void)")
    end = text.index("DWORD CSystemInfo::CalculateCpuSpeed()", begin)
    section = text[begin:end]
    section = replace(section, "{\n\tDWORD dwTickVal;", "{\n#ifdef _M_X64\n\treturn static_cast<DWORD>(__rdtsc());\n#else\n\tDWORD dwTickVal;")
    section = replace(section, "\treturn (dwTickVal);\n}", "\treturn (dwTickVal);\n#endif\n}")
    return text[:begin] + section + text[end:]


def assertions(text):
    text = replace(text, '#include <boost/static_assert.hpp>', '#include <boost/static_assert.hpp>\n#include <intrin.h>')
    # __debugbreak has the same trap semantics and works for x86 and x64.
    return text.replace('_asm { int 3 }', '__debugbreak();')


def tbb_exception(text):
    return replace(text, '    tbb_exception_ptr ( const captured_exception& src ) : my_ptr(std::copy_exception(src)) {}',
                   '#if defined(_MSC_VER) && _MSC_VER >= 1900\n    tbb_exception_ptr ( const captured_exception& src ) : my_ptr(std::make_exception_ptr(src)) {}\n#else\n    tbb_exception_ptr ( const captured_exception& src ) : my_ptr(std::copy_exception(src)) {}\n#endif')


def excel(text):
    text = replace(text, "ct._Narrow_s(&str[0], &*str.begin()+str.size(), '?', &ret[0], str.length());",
                   "ct.narrow(str.data(), str.data()+str.size(), '?', &ret[0]);")
    return replace(text, "ct._Widen_s(&str[0], &*str.begin()+str.size(), &ret[0], str.length());",
                   "ct.widen(str.data(), str.data()+str.size(), &ret[0]);")


def serial_file(text):
    newline = '\r\n' if '\r\n' in text else '\n'
    text = '#include <io.h>' + newline + text
    return replace(text, '\treturn nSize >= 4096 ? TRUE : (m_FileStream->_cnt == nSize ? TRUE : FALSE);',
                   '#if _MSC_VER >= 1900\n\tif (nSize >= 4096) return TRUE;\n\tif (nSize < 0) return FALSE;\n\tconst __int64 position = _ftelli64(m_FileStream);\n\tconst __int64 length = _filelengthi64(_fileno(m_FileStream));\n\treturn position >= 0 && length >= position && length - position == nSize ? TRUE : FALSE;\n#else\n\treturn nSize >= 4096 ? TRUE : (m_FileStream->_cnt == nSize ? TRUE : FALSE);\n#endif')


def random_generator(text):
    return replace(text, '\t\ttypedef std::tr1::variate_generator<Engine, Distribution>\tGenerator;',
                   '\t\t// TR1 variate_generator stored the engine and distribution by value.\n\t\t// Retain those types and sampling semantics with the modern STL.\n\t\tstruct Generator\n\t\t{\n\t\t\tEngine engine;\n\t\t\tDistribution distribution;\n\t\t\tGenerator(const Engine& e, const Distribution& d) : engine(e), distribution(d) {}\n\t\t\tunsigned int operator()() { return distribution(engine); }\n\t\t};')


def cpu_features(text):
    text = replace(text, '#include <math.h>', '#include <math.h>\n#include <intrin.h>')
    begin = text.index('\t__asm', text.index('extern void getCPUInformation'))
    end = text.index('\n\tCPUInfo.bSSE = bSSE;', begin)
    original = text[begin:end]
    native = '''#ifdef _M_X64
    int registers[4] = {};
    __cpuid(registers, 0);
    const unsigned int maxBasicLeaf = static_cast<unsigned int>(registers[0]);
    memcpy(cVendorName, &registers[1], 4);
    memcpy(cVendorName + 4, &registers[3], 4);
    memcpy(cVendorName + 8, &registers[2], 4);
    if (maxBasicLeaf >= 1)
    {
        __cpuid(registers, 1);
        const unsigned int features = static_cast<unsigned int>(registers[3]);
        bSSE2 = (features & 0x04000000u) != 0;
        bSSE = (features & 0x02000000u) != 0;
        bMMX = (features & 0x00800000u) != 0;
    }
    __cpuid(registers, static_cast<int>(0x80000000u));
    const unsigned int maxExtendedLeaf = static_cast<unsigned int>(registers[0]);
    bExt = maxExtendedLeaf >= 0x80000001u;
    bIntelCPU = ::strncmp(cVendorName, "AuthenticAMD", 12) != 0;
    if (bExt)
    {
        __cpuid(registers, static_cast<int>(0x80000001u));
        const unsigned int features = static_cast<unsigned int>(registers[3]);
        b3DNOW = (features & 0x80000000u) != 0;
        if (!bIntelCPU)
        {
            b3DNOW_Ext = (features & 0x40000000u) != 0;
            bMMX_Ext = (features & 0x00400000u) != 0;
        }
    }
    if (bIntelCPU && maxBasicLeaf >= 4)
    {
        __cpuidex(registers, 4, 0);
        nCore = ((static_cast<unsigned int>(registers[0]) >> 26) & 0x3fu) + 1;
    }
    else if (!bIntelCPU && maxExtendedLeaf >= 0x80000008u)
    {
        __cpuid(registers, static_cast<int>(0x80000008u));
        nCore = (static_cast<unsigned int>(registers[2]) & 0xffu) + 1;
    }
#else
'''
    newline = '\r\n' if '\r\n' in text else '\n'
    native = native.replace('\n', newline)
    return text[:begin] + native + original + newline + '#endif' + text[end:]


if __name__ == '__main__':
    if ROOT != Path(r'D:\srcgs\SourceGS64bit\Source'):
        raise SystemExit('Unexpected root')
    patch('SigmaCore/Util/SystemInfo.cpp', system_info)
    patch('SigmaCore/gassert.h', assertions)
    patch('=TBB/include/tbb/tbb_exception.h', tbb_exception)
    patch('SigmaCore/File/Excel/BasicExcel.hpp', excel)
    patch('SigmaCore/File/SerialFile.cpp', serial_file)
    patch('SigmaCore/Math/Random.h', random_generator)
    patch('SigmaCore/SSE2/SSE2.cpp', cpu_features)
    (BACKUP / 'manifest.json').write_text(json.dumps(MANIFEST, indent=2), encoding='utf-8')
    print(f'Patched {len(MANIFEST)} compiler compatibility files. Backup: {BACKUP}')
