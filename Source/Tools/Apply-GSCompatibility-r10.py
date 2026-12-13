"""Native server dispatch syntax, internal message padding, and ODBC indicators."""
from pathlib import Path
import importlib.util
import json
import re

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
patcher = importlib.util.module_from_spec(spec)
spec.loader.exec_module(patcher)
patcher.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r10'


def patch(path, transform):
    patcher.patch(path, transform)
    (patcher.BACKUP / 'manifest.json').write_text(json.dumps(patcher.MANIFEST, indent=2), encoding='utf-8')


for relative in ['AgentServer/GLAgentServer.h', 'FieldServer/GLGaeaServer.h', 'Server/AgentServer.h',
                 'Server/s_CFieldServer.h', 'Server/CacheServer.h', 'Server/AuthServer.h', 'Server/SessionServer.h']:
    def dispatch(text):
        updated, count = re.subn(r'\(\s*(BOOL|void)\s*\)\s*(?=\(\s*\w+::\*Msgfunc)', r'\1 ', text)
        if count != 1:
            raise ValueError('Unexpected dispatch declaration: ' + relative)
        return updated
    patch('RanLogicServer/' + relative, dispatch)
patch('RanLogicServer/Crow/GLCrow.h', lambda text: patcher.replace(text, 'enum SKILL::EMACTION_TYPE;',
      '#if _MSC_VER < 1900\nenum SKILL::EMACTION_TYPE;\n#endif'))


def internal_message(text):
    return patcher.replace(text, 'enum { EMMSG_SIZE = sizeof(NET_MSG_GENERIC)+sizeof(DWORD)+sizeof(GLCHARAG_DATA*)+sizeof(int), };', '''#ifdef _M_X64
        // This DB-to-Agent message owns a native pointer and stays inside the process.
        // Account for pointer alignment and the structure's trailing padding.
        enum {
            POINTER_ALIGNMENT = __alignof(GLCHARAG_DATA*),
            POINTER_OFFSET = (sizeof(NET_MSG_GENERIC)+sizeof(DWORD)+POINTER_ALIGNMENT-1) & ~(POINTER_ALIGNMENT-1),
            EMMSG_SIZE = (POINTER_OFFSET+sizeof(GLCHARAG_DATA*)+sizeof(int)+POINTER_ALIGNMENT-1) & ~(POINTER_ALIGNMENT-1)
        };
#else
        enum { EMMSG_SIZE = sizeof(NET_MSG_GENERIC)+sizeof(DWORD)+sizeof(GLCHARAG_DATA*)+sizeof(int), };
#endif''')


patch('RanLogicServer/Msg/AgentMsg.h', internal_message)


def odbc(text):
    # Only variables actually passed to API length/indicator outputs are widened.
    # Values bound using SQL_C_LONG retain their SQLINTEGER declaration.
    indicators = set()
    for call in re.finditer(r'\b(?:SQLGetData|SQLBindCol|SQLBindParameter|SQLRowCount)\s*\(([^;]+)\)\s*;', text):
        last = re.search(r',\s*&\s*(\w+)\s*(?:\[[^\]]+\])?\s*$', call[1])
        if last:
            indicators.add(last[1])
    if not indicators:
        return text
    def declaration(match):
        body = match[1]
        parts = body.split(',')
        parsed = [re.match(r'\s*(\w+)\s*(?:=|\[|$)', part) for part in parts]
        if not all(parsed) or not any(item[1] in indicators for item in parsed):
            return match[0]
        newline = '\r\n' if '\r\n' in text else '\n'
        return '; '.join(('SQLLEN' if item[1] in indicators else 'SQLINTEGER') + ' ' + part.strip()
                         for part, item in zip(parts, parsed)) + ';'
    return re.sub(r'\bSQLINTEGER\s+([^;]+);', declaration, text)


for path in sorted((root / 'RanLogicServer/Database/ODBC').glob('*.cpp')):
    if odbc(path.read_bytes().decode('latin1')) != path.read_bytes().decode('latin1'):
        patch(str(path.relative_to(root)), odbc)


def item_drop(text):
    start = text.index('class CItemDrop')
    end = text.index('typedef CItemDrop*', start)
    section = text[start:end]
    section = patcher.replace(section, ': fAge(0.0f)', ': sDrop()\n\t\t, fAge(0.0f)')
    newline = '\r\n' if '\r\n' in text else '\n'
    insert = '''
	~CItemDrop() { sDrop.~SDROP_ITEM(); }
	CItemDrop(const CItemDrop& other)
		: sDrop(other.sDrop), fAge(other.fAge), emGroup(other.emGroup), dwHoldGID(other.dwHoldGID),
		  pQuadNode(other.pQuadNode), pCellList(other.pCellList), bLock(other.bLock) {}
	CItemDrop& operator=(const CItemDrop& other)
	{
		if (this != &other) {
			sDrop = other.sDrop; fAge = other.fAge; emGroup = other.emGroup;
			dwHoldGID = other.dwHoldGID; pQuadNode = other.pQuadNode; pCellList = other.pCellList; bLock = other.bLock;
		}
		return *this;
	}
'''.replace('\n', newline)
    closing = section.rindex('};')
    section = section[:closing] + insert + section[closing:]
    return text[:start] + section + text[end:]


patch('RanLogic/Item/GLItem.h', item_drop)
print('Patched server compatibility files:', len(patcher.MANIFEST))
