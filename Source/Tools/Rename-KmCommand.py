from pathlib import Path
from datetime import datetime
import shutil

root=Path(__file__).resolve().parents[1]
rel='RanLogicClient/Command/dxincommand.cpp'
p=root/rel
s=p.read_bytes().decode('latin1')
old='m_GmCommandData.insert(COMMAND_DATA_VALUE("/makeitem", boost::bind(&GameCommand::Whysoserious, this, _1)));'
alias='    m_GmCommandData.insert(COMMAND_DATA_VALUE("/whysoserious", boost::bind(&GameCommand::Whysoserious, this, _1)));\r\n'
if s.count(old)!=1 or s.count(alias)!=1 or '"/km"' in s:raise RuntimeError('Unexpected command registration')
s=s.replace(old,old.replace('"/makeitem"','"/km"')).replace(alias,'')
saved=root/'Tools/Backups'/(datetime.now().strftime('%Y%m%d-%H%M%S')+'-km-command')/rel
saved.parent.mkdir(parents=True,exist_ok=True)
shutil.copy2(p,saved)
p.write_bytes(s.encode('latin1'))
print('Item creation command: /km')
print('Backup:',saved)
