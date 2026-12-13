"""Record compiled native hooks and delay imports; do not launch the tools."""
from pathlib import Path
from datetime import datetime
import importlib.util,json,re,shutil,subprocess

root=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('a',root/'Tools/Audit-GSDirectXExecutables.py')
a=importlib.util.module_from_spec(spec);spec.loader.exec_module(a)
origin=json.loads((root/'Tools/native-dbghelp-routing-origin.json').read_text())
text=(root/'Tools/build-available-Build-Release-x64.log').read_text(encoding='utf-8-sig',errors='replace')
if 'Build succeeded.' not in text or 'Build FAILED.' in text:raise SystemExit('Native routing build incomplete')
system=Path(r'C:\Windows\System32\dbghelp.dll')
system_info=a.pe_info(system)
if system_info['machine']!='0x8664':raise SystemExit('System dbghelp is not x64')
dumpbin=Path(r'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.50.35717\bin\Hostx64\x64\dumpbin.exe')
rows={}
for name in origin['projects']:
    path=root/'_Bin/x64/Release'/(name+'.exe');info=a.pe_info(path)
    if info['machine']!='0x8664' or 'dbghelp.dll' not in [value.lower() for value in info['delay_imports']]:
        raise SystemExit('Expected native delay import: '+str(path))
    if 'dbghelp.dll' in [value.lower() for value in info['normal_imports']]:raise SystemExit('Eager local dbghelp import remains')
    obj=root/'_Obj/x64/Release'/name/'stdafx.obj'
    symbols=subprocess.run([str(dumpbin),'/symbols',str(obj)],capture_output=True,text=True)
    public_symbol=bool(re.search(r'SECT\w+[^\n]*External[^\n]*__pfnDliNotifyHook2',symbols.stdout))
    # /GL uses an anonymous LTCG object rather than a COFF symbol listing.
    ltcg_hook=('ANONYMOUS OBJECT' in symbols.stdout and
               all(value in obj.read_bytes() for value in
                   (b'__pfnDliNotifyHook2',b'GSLoadSystemDbgHelp',b'GetSystemDirectoryA',b'LoadLibraryExA')))
    if symbols.returncode or not (public_symbol or ltcg_hook):
        raise SystemExit('Compiled system DLL hook is missing: '+str(obj))
    rows[path.name]={'path':str(path),'sha256':info['sha256'],'dll':'dbghelp.dll',
                     'resolved_system_path':str(system),'system_dll_sha256':system_info['sha256'],
                     'compiled_delay_hook_verified':True}
output=root/'Tools/native-dbghelp-routing-status.json'
if output.exists():shutil.copy2(output,Path(origin['backup'])/(datetime.now().strftime('%H%M%S-')+output.name))
output.write_text(json.dumps({'created_at':datetime.now().isoformat(),'executables':rows,
                             'applications_executed':False},indent=2),encoding='utf-8')
print('Verified native system dbghelp hooks:',len(rows))
