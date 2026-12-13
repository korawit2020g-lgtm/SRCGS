"""Select the six required x64 programs and their real project dependencies."""
from pathlib import Path
from datetime import datetime
import re
import json
import hashlib
import shutil
import uuid

root=Path(__file__).resolve().parents[1]
main=root/'Smtm_2026_x64.sln'
original=main.read_bytes()
content=original.decode('utf-8-sig').replace('\r\n','\n')
rows=re.findall(r'(?ms)^Project\("([^"\n]+)"\) = "([^"\n]+)", "([^"\n]+\.vcxproj)", "([^"\n]+)"\n(.*?)^EndProject',content)
by_guid={r[3]:r for r in rows}
required={'AgentServer':'AgentServer.exe','FieldServer':'FieldServer.exe','LoginServer':'LoginServer.exe',
          'SessionServer':'SessionServer.exe','Basic':'Game.exe','Emulator':'Emulator.exe'}
selected=set()
def include(guid):
    if guid in selected:return
    selected.add(guid)
    for dep in re.findall(r'(?m)^\s*(\{[^}]+\}) = \1',by_guid[guid][4]):include(dep)
for row in rows:
    if row[1] in required:include(row[3])
if {r[1] for r in rows if r[1] in required} != set(required):raise SystemExit('Required executable project missing')
def config(m):
    return m[1]+''.join(line for line in m[2].splitlines(True) if re.search(r'^\s*Release\|x64\s*=',line))+m[3]
content=re.sub(r'(?ms)(GlobalSection\(SolutionConfigurationPlatforms\) = preSolution\n)(.*?)(\s*EndGlobalSection)',config,content)
def mappings(m):
    lines=[]
    for line in m[2].splitlines(True):
        if '.Release|x64.' not in line:continue
        guid=re.search(r'\{[^}]+\}',line)[0]
        if '.Build.0' in line and guid not in selected:continue
        lines.append(line)
    return m[1]+''.join(lines)+m[3]
content=re.sub(r'(?ms)(GlobalSection\(ProjectConfigurationPlatforms\) = postSolution\n)(.*?)(\s*EndGlobalSection)',mappings,content)
manifest_path=root/'Tools/core-x64-profile.json'
profile_guid='{'+str(uuid.uuid4()).upper()+'}'
if manifest_path.exists():profile_guid=json.loads(manifest_path.read_text())['solution_guid']
content=re.sub(r'(\bSolutionGuid\s*=\s*)\{[^}]+\}',lambda m:m[1]+profile_guid,content)
output=root/'Core_2026_x64.sln'
data=content.replace('\n','\r\n').encode('utf-8')
manifest={'created_at':datetime.now().isoformat(),'required_executables':required,'configuration':'Release|x64',
          'solution':str(output),'solution_guid':profile_guid,'profile_sha256':hashlib.sha256(data).hexdigest(),
          'main_solution_sha256':hashlib.sha256(original).hexdigest(),'selected_projects':[r[1] for r in rows if r[3] in selected],
          'build_verified':False,'runtime_verified':False}
for path,payload in [(output,data),(manifest_path,json.dumps(manifest,indent=2).encode('utf-8'))]:
    if path.exists() and path.read_bytes()!=payload:
        backup=root/'Tools/Backups/20261004-core-profile'/(datetime.now().strftime('%H%M%S-%f-')+path.name)
        backup.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(path,backup)
    path.write_bytes(payload)
if main.read_bytes()!=original:raise SystemExit('Original x64 solution changed')
print('Core Release x64 profile:',len(selected),'projects; six required executables.')
