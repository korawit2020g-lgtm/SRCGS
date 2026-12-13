"""Engine templates, DirectX API sizes, and x64 CPU detection."""
from pathlib import Path
import importlib.util
import json
import re

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
patcher = importlib.util.module_from_spec(spec)
spec.loader.exec_module(patcher)
patcher.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r6'


def patch(path, transform):
    patcher.patch(path, transform)
    (patcher.BACKUP / 'manifest.json').write_text(json.dumps(patcher.MANIFEST, indent=2), encoding='utf-8')


def resource(text):
    if text.count('MULTI_INDEX_QUEUE::nth_index<') != 2:
        raise ValueError('Unexpected dependent index types')
    return text.replace('MULTI_INDEX_QUEUE::nth_index<', 'MULTI_INDEX_QUEUE::template nth_index<')


patch('enginelib/ResourceManager.h', resource)
patch('enginelib/PhysX/foundation/PsAllocator.h', lambda text: patcher.replace(text, '#include <typeinfo.h>', '#if _MSC_VER >= 1900\n#include <typeinfo>\n#else\n#include <typeinfo.h>\n#endif'))
patch('enginelib/DxMeshs/FrameMesh/NSXFormatLoader.cpp', lambda text: patcher.replace(text, 'DWORD  Size = 0;', 'SIZE_T Size = 0;'))


def frame_sizes(text):
    for name in ['cbSize', 'cchName', 'dwSize']:
        pattern = r'\bDWORD(?=\s+' + name + r'\s*;)'
        text, count = re.subn(pattern, 'SIZE_T', text)
        if count == 0:
            raise ValueError('Missing API size variable ' + name)
    return text


patch('enginelib/DxMeshs/FrameMesh/DxFrameMesh.cpp', frame_sizes)
patch('enginelib/DxMeshs/SkinMesh/DxSkinPieceContainer.cpp', lambda text: patcher.replace(text,
      'BOOST_FOREACH( std::set<TSTRING>::value_type& iter, m_setExportEffTexture_NoHave_TextureName )',
      'BOOST_FOREACH( const std::set<TSTRING>::value_type& iter, m_setExportEffTexture_NoHave_TextureName )'))


def render_cpu(text):
    text = patcher.replace(text, '#include <map>', '#include <map>\n#ifdef _M_X64\n#include <intrin.h>\n#endif')
    newline = '\r\n' if '\r\n' in text else '\n'
    for function, native in [
        ('isMMXSupported', '''#ifdef _M_X64
        int registers[4];
        __cpuid(registers, 1);
        fSupported = registers[3] & 0x00800000;
#else
'''),
        ('isISSESupported', '''#ifdef _M_X64
        int registers[4];
        __cpuid(registers, 1);
        processor = registers[0];
        features = registers[3];
        __cpuid(registers, static_cast<int>(0x80000000u));
        if (static_cast<unsigned int>(registers[0]) >= 0x80000001u) {
            __cpuid(registers, static_cast<int>(0x80000001u));
            ext_features = registers[3];
        }
#else
''')]:
        start = text.index('bool ' + function)
        asm = text.index('\t\t__asm', start)
        end = text.index('\n\t\t}', asm) + len('\n\t\t}')
        text = text[:asm] + native.replace('\n', newline) + text[asm:end] + newline + '#endif' + text[end:]
    return text


patch('enginelib/DxTools/RENDERPARAM.cpp', render_cpu)


def vertex(text):
    begin = text.index('struct VERTEXCOLORTEX\n'.replace('\n', '\r\n' if '\r\n' in text else '\n'))
    brace = text.index('{', begin) + 1
    # Match legacy behavior: callers populate the vertex before drawing it.
    newline = '\r\n' if '\r\n' in text else '\n'
    return text[:brace] + newline + '\tVERTEXCOLORTEX() {}' + text[brace:]


patch('enginelib/DxTools/DxVertexFVF.h', vertex)


def text_header(text):
    for old, new in [('SetTextData ( int nIndex, DWORD dwData )', 'SetTextData ( int nIndex, DWORD_PTR dwData )'),
                     ('SetTextDataEx ( int nIndex, DWORD dwData )', 'SetTextDataEx ( int nIndex, DWORD_PTR dwData )'),
                     ('DWORD GetTextData (', 'DWORD_PTR GetTextData ('),
                     ('DWORD GetTextDataEx (', 'DWORD_PTR GetTextDataEx (')]:
        text = patcher.replace(text, old, new)
    return text


def text_cpp(text):
    for old, new in [('CBasicTextBox::SetTextDataEx ( int nIndex, DWORD dwData )', 'CBasicTextBox::SetTextDataEx ( int nIndex, DWORD_PTR dwData )'),
                     ('DWORD\tCBasicTextBox::GetTextDataEx (', 'DWORD_PTR\tCBasicTextBox::GetTextDataEx ('),
                     ('DWORD CBasicTextBox::GetTextData (', 'DWORD_PTR CBasicTextBox::GetTextData ('),
                     ('return (DWORD)m_TextBox[nIndex].m_dwDataEx;', 'return m_TextBox[nIndex].m_dwDataEx;'),
                     ('return static_cast<DWORD>(m_TextBox[nIndex].m_dwData);', 'return m_TextBox[nIndex].m_dwData;')]:
        text = patcher.replace(text, old, new)
    return text


patch('enginelib/GUInterface/BasicTextBox.h', text_header)
patch('enginelib/GUInterface/BasicTextBoxSimple.cpp', text_cpp)


def packet(text):
    text = patcher.replace(text, 'HEAD_SIZE   = sizeof(NET_MSG_GENERIC) + sizeof(size_t) + sizeof(unsigned int),',
                          'HEAD_SIZE   = sizeof(NET_MSG_GENERIC) + sizeof(unsigned int) + sizeof(unsigned int),')
    return patcher.replace(text, '    size_t m_DataSize;',
                          '    // Preserve the existing 32-bit wire length on every platform.\n    unsigned int m_DataSize;')


patch('RanLogic/s_NetGlobal.h', packet)
patch('RanLogic/Crow/ItemGenType.h', lambda text: patcher.replace(text, '    union\n    {\n        struct { DWORD     dwMoney; };',
      '    union RESULT_DATA\n    {\n        RESULT_DATA() {}\n        struct { DWORD     dwMoney; };'))


def inventory(text):
    start = text.index('struct SINVENITEM\r\n' if '\r\n' in text else 'struct SINVENITEM\n')
    end = text.index('struct SINVEN_POS', start)
    section = text[start:end]
    section = section.replace(': wBackX(0)', ': sSaveData()\r\n\t\t, wBackX(0)' if '\r\n' in text else ': sSaveData()\n\t\t, wBackX(0)')
    section = section.replace(': wBackX( _wPosX )', ': sSaveData()\r\n\t\t, wBackX( _wPosX )' if '\r\n' in text else ': sSaveData()\n\t\t, wBackX( _wPosX )')
    lifecycle = '''	~SINVENITEM() { sSaveData.~SINVENITEM_SAVE(); }
	SINVENITEM(const SINVENITEM& other)
		: sSaveData(other.sSaveData), wBackX(other.wBackX), wBackY(other.wBackY), bNew(other.bNew) {}
	SINVENITEM& operator=(const SINVENITEM& other)
	{
		if (this != &other) {
			sSaveData = other.sSaveData;
			wBackX = other.wBackX; wBackY = other.wBackY; bNew = other.bNew;
		}
		return *this;
	}

'''
    newline = '\r\n' if '\r\n' in text else '\n'
    index = section.index('\tbool operator==')
    section = section[:index] + lifecycle.replace('\n', newline) + section[index:]
    return text[:start] + section + text[end:]


patch('RanLogic/Item/GLItem.h', inventory)
print('Patched engine compatibility files:', len(patcher.MANIFEST))
