"""Pointer-sized MFC callbacks and native x64 audio/compiler compatibility."""
from pathlib import Path
import importlib.util
import json
import re
import hashlib

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
patcher = importlib.util.module_from_spec(spec)
spec.loader.exec_module(patcher)
patcher.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r3'


def resumable_patch(relative, transform):
    path = root / relative
    backup = patcher.BACKUP / relative
    original = backup.read_bytes() if backup.exists() else path.read_bytes()
    changed = transform(original.decode('latin1')).encode('latin1')
    if changed == original or path.read_bytes() not in (original, changed):
        raise ValueError('Unexpected current content: ' + relative)
    if not backup.exists():
        backup.parent.mkdir(parents=True, exist_ok=True)
        backup.write_bytes(original)
    if path.read_bytes() != changed:
        path.write_bytes(changed)
    patcher.MANIFEST.append({'file': relative, 'before': hashlib.sha256(original).hexdigest(),
                            'after': hashlib.sha256(changed).hexdigest(), 'backup': str(backup.relative_to(root))})
    (patcher.BACKUP / 'manifest.json').write_text(json.dumps(patcher.MANIFEST, indent=2), encoding='utf-8')


patcher.patch = resumable_patch


def replacements(*pairs):
    def transform(text):
        for old, new in pairs:
            text = patcher.replace(text, old, new)
        return text
    return transform


for stem in ['CJFlatComboBox', 'flatedit', 'MacProgressCtrl', 'MultiSlider']:
    for extension in ['.h', '.cpp']:
        patcher.patch('MfcExLib/ExLibs/' + stem + extension,
                      lambda text: text.replace('OnTimer(UINT nIDEvent)', 'OnTimer(UINT_PTR nIDEvent)'))
patcher.patch('MfcExLib/ExLibs/Bubble.h', replacements(
    ('afx_msg LONG OnSetText(UINT, LONG lParam);', 'afx_msg LRESULT OnSetText(WPARAM, LPARAM lParam);')))
patcher.patch('MfcExLib/ExLibs/Bubble.cpp', replacements(
    ('afx_msg LONG CBubble::OnSetText(UINT, LONG lParam)', 'afx_msg LRESULT CBubble::OnSetText(WPARAM, LPARAM lParam)'),
    ('return static_cast<LONG>(CWnd::Default());', 'return CWnd::Default();')))
patcher.patch('MfcExLib/ExLibs/FECFileDialog.h', replacements(
    ('virtual int DoModal();', 'virtual INT_PTR DoModal();')))
patcher.patch('MfcExLib/ExLibs/FECFileDialog.cpp', replacements(
    ('int CFECFileDialog::DoModal()', 'INT_PTR CFECFileDialog::DoModal()'),
    ('int ret = (int)CFileDialog::DoModal();', 'INT_PTR ret = CFileDialog::DoModal();')))
patcher.patch('MfcExLib/ExLibs/FolderDlg.h', replacements(
    ('INT DoModal(void);', 'INT_PTR DoModal(void);')))
patcher.patch('MfcExLib/ExLibs/FolderDlg.cpp', replacements(
    ('INT CFolderDlg::DoModal(void)', 'INT_PTR CFolderDlg::DoModal(void)')))


def clocks(text):
    text = patcher.replace(text, '#include <string>', '#include <string>\n#ifdef _M_X64\n#include <intrin.h>\n#endif')
    for name, high, low in [('CLOCKCHK_ST', 'dwShi', 'dwSlo'), ('CLOCKCHK_ED', 'dwEhi', 'dwElo')]:
        start = text.index('inline void ' + name)
        asm = text.index('\t\t__asm', start)
        end = text.index('\n\t\t}', asm) + len('\n\t\t}')
        original = text[asm:end]
        native = ('#ifdef _M_X64\n\t\tconst unsigned __int64 ticks = __rdtsc();\n'
                  f'\t\t{high} = static_cast<DWORD>(ticks >> 32);\n'
                  f'\t\t{low} = static_cast<DWORD>(ticks);\n#else\n')
        native = native.replace('\n', '\r\n') if '\r\n' in text else native
        ending = '\r\n#endif' if '\r\n' in text else '\n#endif'
        text = text[:asm] + native + original + ending + text[end:]
    return text


patcher.patch('enginelib/DxTools/DebugSet.h', clocks)
patcher.patch('RanLogic/RANPARAM.h', replacements(
    ('enum language::SERVICENATION;\nenum language::EMPROVIDE_LANGFLAG;',
     '// Both enums are already defined by DxFontDefine.h above.\n#if _MSC_VER < 1900\nenum language::SERVICENATION;\nenum language::EMPROVIDE_LANGFLAG;\n#endif')))
patcher.patch('BugTrap/ThemeXP.h', replacements(
    ('#include <tmschema.h>', '#if _MSC_VER >= 1900\n#include <vssym32.h>\n#else\n#include <tmschema.h>\n#endif')))
patcher.patch('=MsgPack/src/objectc.c', lambda text: text.replace('"PRIu64', '" PRIu64').replace('"PRIi64', '" PRIi64'))


def faad(text):
    return patcher.replace(text, '  #if defined(_WIN32) && !defined(__MINGW32__)',
                           '  #if defined(_MSC_VER) && _MSC_VER >= 1900\n    // The UCRT supplies lrintf with the current rounding mode.\n    #define HAS_LRINTF\n  #elif defined(_WIN32) && !defined(__MINGW32__)')


patcher.patch('ThirdParty/faad/libfaad/common.h', faad)


def vorbis(text):
    text = patcher.replace(text, '#  define VORBIS_FPU_CONTROL\n\ntypedef ogg_int16_t vorbis_fpu_control;\n\nstatic __inline int vorbis_ftoi(double f){',
                           '#  define VORBIS_FPU_CONTROL\n#ifdef _M_X64\n#include <emmintrin.h>\n#endif\n\ntypedef ogg_int16_t vorbis_fpu_control;\n\nstatic __inline int vorbis_ftoi(double f){')
    return patcher.replace(text, '\tint i;\n\t__asm{\n\t\tfld f\n\t\tfistp i\n\t}\n\treturn i;',
                           '#ifdef _M_X64\n\treturn _mm_cvtsd_si32(_mm_set_sd(f));\n#else\n\tint i;\n\t__asm{\n\t\tfld f\n\t\tfistp i\n\t}\n\treturn i;\n#endif')


patcher.patch('ThirdParty/libvorbis/lib/os.h', vorbis)


def fixed(text):
    return patcher.replace(text, '# elif defined(FPM_64BIT)', '# elif defined(FPM_64BIT) || (defined(_M_X64) && defined(FPM_INTEL))')


for path in ['ThirdParty/libmad/fixed.h', 'ThirdParty/libmad/mad.h', 'ThirdParty/libmad/msvc++/mad.h']:
    patcher.patch(path, fixed)


def flac_swap(text):
    start = text.index('static void local_swap32_block_')
    asm = text.index('\t__asm {', start)
    end = text.index('\n\t}', asm) + len('\n\t}')
    original = text[asm:end]
    native = '#ifdef _M_X64\n\twhile (len--) {\n\t\t*start = local_swap32_(*start);\n\t\t++start;\n\t}\n#else\n'
    native = native.replace('\n', '\r\n') if '\r\n' in text else native
    return text[:asm] + native + original + ('\r\n#endif' if '\r\n' in text else '\n#endif') + text[end:]


patcher.patch('ThirdParty/libFLAC/bitreader.c', flac_swap)


def cpu(text):
    text = patcher.replace(text, '#include "cpu_detect.h"', '#include "cpu_detect.h"\n#ifdef _M_X64\n#include <intrin.h>\n#endif')
    text = patcher.replace(text, '    _asm ', '''#ifdef _M_X64
    int registers[4];
    __cpuid(registers, 1);
    if (registers[3] & (1 << 23)) res |= SUPPORT_MMX;
    if (registers[3] & (1 << 25)) res |= SUPPORT_SSE;
    __cpuid(registers, static_cast<int>(0x80000000u));
    if (static_cast<unsigned int>(registers[0]) >= 0x80000001u) {
        __cpuid(registers, static_cast<int>(0x80000001u));
        if (static_cast<unsigned int>(registers[3]) & 0x80000000u) res |= SUPPORT_3DNOW;
    }
#else
    _asm ''')
    return patcher.replace(text, '    return res & ~_dwDisabledISA;', '#endif\n    return res & ~_dwDisabledISA;')


patcher.patch('ThirdParty/soundtouch/source/SoundTouch/cpu_detect_x86_win.cpp', cpu)
patcher.patch('ThirdParty/soundtouch/include/STTypes.h', replacements(
    ('    #if (WIN32 || __i386__ || __x86_64__)',
     '    // This legacy MMX/3DNow implementation requires 32-bit registers.\n    // Native MSVC x64 uses the existing C++ processing implementation.\n    #if (WIN32 || __i386__ || __x86_64__) && !defined(_M_X64)')))

(patcher.BACKUP / 'manifest.json').write_text(json.dumps(patcher.MANIFEST, indent=2), encoding='utf-8')
print(f'Patched {len(patcher.MANIFEST)} compatibility files. Backup: {patcher.BACKUP}')
