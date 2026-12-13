"""Back up and set the requested Emulator map list without a file dialog."""
from pathlib import Path
from datetime import datetime
import hashlib,json,shutil
root=Path(__file__).resolve().parents[1]
source=root/'Emulator/EmulatorViewD3d.cpp'
before=source.read_bytes()
start=before.index(b'    if (m_bAuto && Load(CATAGORY_MAPFILE,')
end=before.index(b'    int nBool = 0;',start)
replacement=(b'    // Use the requested map list for every PLAY, without opening a file dialog.\r\n'
             b'    m_strMapList = _T("mapslist.luc");\r\n'
             b'    Save(CATAGORY_MAPFILE, _T("%s"), m_strMapList.GetString());\r\n\r\n')
after=before[:start]+replacement+before[end:]
after=after.replace(b'm_strMapList = GLogicData::GetInstance().GetMapListFileName().c_str(); //"mapslist.mst";',
                    b'm_strMapList = _T("mapslist.luc");',1)
if not Path(r'D:\srcgs\Client EP9\Data\GLogic\mapslist.luc').is_file():
    raise SystemExit('Requested map list is missing')
backup=root/'Tools/Backups'/(datetime.now().strftime('%Y%m%d-%H%M%S')+'-emulator-auto-map')
backup.mkdir(parents=True)
paths=[source,root/'_Bin/x64/Release/Emulator.exe',Path(r'D:\srcgs\Client EP9\Emulator.exe'),
       Path(r'D:\srcgs\Client EP9\Emulator.ini')]
rows=[]
for i,path in enumerate(paths):
    saved=backup/(str(i)+'-'+path.name);shutil.copy2(path,saved)
    rows.append({'path':str(path),'backup':str(saved),'sha256':hashlib.sha256(path.read_bytes()).hexdigest()})
source.write_bytes(after)
report={'created_at':datetime.now().isoformat(),'backup':str(backup),'files':rows,
        'source_after_sha256':hashlib.sha256(after).hexdigest(),'map_file':'mapslist.luc',
        'original_files_deleted':False}
(root/'Tools/emulator-auto-map-origin.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('Patched Emulator map selection. Backup:',backup)
