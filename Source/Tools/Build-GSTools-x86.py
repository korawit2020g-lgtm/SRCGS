"""Build the separate temporary x86 tools without changing native x64 outputs."""
from pathlib import Path
from datetime import datetime
import argparse
import os
import re
import shutil
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument('--dependencies',action='store_true')
parser.add_argument('--target',default='Build')
args = parser.parse_args()
if args.target in {'Clean','Rebuild'}: raise SystemExit('Use incremental Build; Clean/Rebuild is disabled.')
solution = root / ('NativeDependencies_2026_x86.sln' if args.dependencies else 'Tools_2026_x86.sln')
log = root / ('Tools/build-tools-x86-' + ('dependencies-' if args.dependencies else '') + args.target.replace(';','-') + '.log')
if log.exists():
    history=root/'Tools/BuildHistory'; history.mkdir(exist_ok=True)
    shutil.copy2(log,history/(datetime.now().strftime('%Y%m%d-%H%M%S-%f-')+log.name))
projects = re.findall(r'^Project\("[^"\n]+"\) = "([^"]+)", "([^"]+\.vcxproj)"', solution.read_text(), re.M)
inputs=[(solution,'Build')]
if args.target!='Build':
    inputs=[]
    for name in args.target.split(';'):
        match=[path for display,path in projects if display==name]
        if len(match)!=1: raise SystemExit('Unknown x86 tool target: '+name)
        inputs.append((root/match[0],'Build'))
msbuild=r'C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe'
environment={k.upper():v for k,v in os.environ.items()}
result_code=0
for index,(path,target) in enumerate(inputs):
    command=[msbuild,str(path),'/t:'+target,'/p:SolutionDir='+str(root)+'\\','/p:Configuration=Release',
             '/p:Platform=Win32','/p:PreferredToolArchitecture=x64','/m:2','/nr:false','/noconsolelogger','/fl',
             '/flp:logfile='+str(log)+';verbosity=normal'+(';append' if index else '')]
    result=subprocess.run(command,cwd=root,env=environment)
    result_code=result_code or result.returncode
if not args.dependencies:
    staged=subprocess.run([sys.executable,str(root/'Tools/Stage-GSToolsRuntime-x86.py')],cwd=root)
    result_code=result_code or staged.returncode
print('Log:',log)
raise SystemExit(result_code)
