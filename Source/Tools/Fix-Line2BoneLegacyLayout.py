from pathlib import Path
from datetime import datetime
import shutil
root=Path(__file__).resolve().parents[1]
path=root/'EngineLib/DxEffect/Char/DxEffCharLine2BoneEff.cpp'
text=path.read_bytes().decode('latin1')
if '#include "DxEffCharLine2BoneLegacy.h"' in text: raise SystemExit('Already patched; no change')
backup=root/'Tools/Backups'/datetime.now().strftime('%Y%m%d-%H%M%S-line2bone-legacy')
backup.mkdir(parents=True)
shutil.copy2(path,backup/path.name)
text=text.replace('#include "./DxEffCharLine2BoneEff.h"', '#include "./DxEffCharLine2BoneEff.h"\r\n#include "DxEffCharLine2BoneLegacy.h"',1)
text=text.replace('EFFCHAR_PROPERTY_LINE2BONEEFF_0101 pProperty;', 'line2bone_legacy::Property101 pProperty = {};',1)
text=text.replace('SFile.ReadBuffer( &pProperty, sizeof(EFFCHAR_PROPERTY_LINE2BONEEFF_0101) );\r\n\tm_Property.Assign( pProperty );', 'SFile.ReadBuffer( &pProperty, sizeof(pProperty) );\r\n\tline2bone_legacy::CopyValues(m_Property, pProperty);',1)
old='SFile.ReadBuffer( &m_Property, sizeof(m_Property) );'
assert text.count(old)==2
text=text.replace(old,'line2bone_legacy::Property102_103 diskProperty = {};\r\n\tSFile.ReadBuffer( &diskProperty, sizeof(diskProperty) );\r\n\tline2bone_legacy::CopyValues(m_Property, diskProperty);')
text=text.replace('SFile << (DWORD) ( sizeof(m_Property) );','line2bone_legacy::Property102_103 diskProperty = {};\r\n\tline2bone_legacy::CopyValues(diskProperty, m_Property);\r\n\tSFile << (DWORD) ( sizeof(diskProperty) );',1)
text=text.replace('SFile.WriteBuffer ( &m_Property, sizeof(m_Property) );','SFile.WriteBuffer ( &diskProperty, sizeof(diskProperty) );',1)
path.write_bytes(text.encode('latin1'))
print('Patched:',path)
print('Backup:',backup)
