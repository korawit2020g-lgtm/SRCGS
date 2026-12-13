from pathlib import Path
from datetime import datetime
import shutil

root = Path(__file__).resolve().parents[1]
backup = root/'Tools/Backups'/(datetime.now().strftime('%Y%m%d-%H%M%S')+'-runtime-material-previews')
edits = {
    'VisualMaterialLib/DxVisualMaterial.h': (
        b'void CreateDataFX();',
        b'void CreateDataFX( BOOL bCreateCommandPreviews = TRUE );'),
    'VisualMaterialLib/DxVisualMaterial.cpp': (
        b'void DxVisualMaterial::CreateDataFX()',
        b'void DxVisualMaterial::CreateDataFX( BOOL bCreateCommandPreviews )'),
    'VisualMaterialLib/Manager/VisualMaterialFX.cpp': (
        b'sVisualMaterial.CreateDataFX();',
        b'// Runtime needs the material shader, not the editor command thumbnails.\r\n'
        b'    sVisualMaterial.CreateDataFX( FALSE );'),
}
prepared = {}
for name, (old, new) in edits.items():
    data = (root/name).read_bytes()
    if data.count(old) != 1:
        raise SystemExit('Expected unique pattern: '+name)
    prepared[name] = data.replace(old,new)
name = 'VisualMaterialLib/DxVisualMaterial.cpp'
data = prepared[name]
start = data.index(b'void DxVisualMaterial::CreateDataFX(')
end = data.index(b'void DxVisualMaterial::RenderLineNow()',start)
section = data[start:end]
old = b'            else\r\n            {'
if section.count(old) != 1:
    raise SystemExit('Expected one non-core command branch')
prepared[name] = data[:start]+section.replace(old,b'            else if ( bCreateCommandPreviews )\r\n            {')+data[end:]
for name in list(edits)+['_Bin/x64/Release/Game.exe','_Bin/x64/Release/Game.pdb','_Lib/x64/Release/VisualMaterialLib.lib']:
    source = root/name
    if source.is_file():
        saved = backup/name
        saved.parent.mkdir(parents=True,exist_ok=True)
        shutil.copy2(source,saved)
for name,data in prepared.items():
    (root/name).write_bytes(data)
print('Updated',len(prepared),'files; backup:',backup)
