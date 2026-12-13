from pathlib import Path
from datetime import datetime
import shutil

root = Path(__file__).resolve().parents[1]
rel = 'Basic/Basic.cpp'
p = root/rel
s = p.read_bytes().decode('utf-16')
changes = [
    ('\tMSG msg;\r\n\tBOOL bGotMsg;', '\tMSG msg = {};\r\n\tBOOL bGotMsg;'),
    ('\t\t\tDispatchMessage(&msg);', '''\t\t\t// PeekMessageW returns Unicode WM_CHAR values. Dispatching as ANSI
\t\t\t// reinterprets Thai UTF-16 values before the Unicode input receiver.
\t\t\t::DispatchMessageW(&msg);'''.replace('\n','\r\n')),
]
for old,new in changes:
    if s.count(old)!=1:raise RuntimeError('Unexpected message pump')
    s=s.replace(old,new)
backup=root/'Tools/Backups'/(datetime.now().strftime('%Y%m%d-%H%M%S')+'-thai-message-pump')/rel
backup.parent.mkdir(parents=True,exist_ok=True)
shutil.copy2(p,backup)
p.write_bytes(s.encode('utf-16'))
print('Unicode message retrieval and dispatch now match:',p)
print('Backup:',backup)
