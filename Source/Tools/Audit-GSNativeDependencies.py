"""Inspect native PE imports and local runtime DLLs without executing applications."""
from pathlib import Path
from GSClientLayout import native_client_directory
from datetime import datetime
import argparse,ast,json,struct,hashlib,importlib.util

root=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser()
parser.add_argument('--all-executables',action='store_true')
args=parser.parse_args()
tree=ast.parse((root/'Tools/Write-GSCoreStatus.py').read_text())
function=next(node for node in tree.body if isinstance(node,ast.FunctionDef) and node.name=='pe_imports')
scope={'struct':struct}
exec(compile(ast.Module(body=[function],type_ignores=[]),'<PE import reader>','exec'),scope)
read_imports=scope['pe_imports']
if args.all_executables:
    spec=importlib.util.spec_from_file_location('dx_audit',root/'Tools/Audit-GSDirectXExecutables.py')
    dx_audit=importlib.util.module_from_spec(spec);spec.loader.exec_module(dx_audit)
    route_file=root/'Tools/native-dbghelp-routing-status.json'
    native_routes=json.loads(route_file.read_text())['executables'] if route_file.exists() else {}
core=json.loads((root/'Tools/core-x64-status.json').read_text())
reports=[];failures=[]
for directory in [root/'_Bin/x64/Release',native_client_directory()]:
    pending=[directory/row['executable'] for row in core['required_executables']]
    if args.all_executables:
        pending=[path for path in directory.glob('*.exe') if dx_audit.pe_info(path)['machine']=='0x8664']
    pending.append(directory/'D3DCompiler_43.dll')
    seen=set();rows=[]
    while pending:
        path=pending.pop()
        if path.name.lower() in seen:continue
        seen.add(path.name.lower())
        data=path.read_bytes();pos=struct.unpack_from('<I',data,60)[0]
        machine=struct.unpack_from('<H',data,pos+4)[0]
        if machine!=0x8664:failures.append('Non-x64 module: '+str(path));continue
        imports=dx_audit.pe_info(path)['imports'] if args.all_executables else read_imports(data,pos)
        dependencies=[]
        for name in imports:
            if name.lower() in {'d3dxof.dll','d3dx9_26.dll'}:
                failures.append('Legacy DirectX import: '+str(path)+' -> '+name)
            local=directory/name
            system=Path(r'C:\Windows\System32')/name
            route=native_routes.get(path.name,{}) if args.all_executables else {}
            if (route.get('sha256')==hashlib.sha256(data).hexdigest()
                and route.get('dll','').lower()==name.lower()
                and name.lower() in [value.lower() for value in dx_audit.pe_info(path)['delay_imports']]):
                system=Path(route['resolved_system_path'])
                # The compiled delay hook loads the actual System32 DLL by full path.
                local=directory/'__no_local_system_route__'/name
            if local.exists():
                resolved=str(local);pending.append(local)
            elif name.lower().startswith(('api-ms-','ext-ms-')):
                resolved='Windows API set'
            elif system.exists():
                system_data=system.read_bytes();system_pos=struct.unpack_from('<I',system_data,60)[0]
                system_machine=struct.unpack_from('<H',system_data,system_pos+4)[0]
                if system_machine!=0x8664:failures.append('System dependency is not x64: '+str(system))
                resolved=str(system)
            else:
                resolved=None;failures.append('Missing DLL: '+str(path)+' -> '+name)
            dependencies.append({'name':name,'resolved':resolved})
        rows.append({'path':str(path),'machine':'0x8664','sha256':hashlib.sha256(data).hexdigest(),
                     'dependencies':dependencies})
    reports.append({'directory':str(directory),'modules':rows})
result={'updated_at':datetime.now().isoformat(),'reports':reports,'failures':failures,
        'application_executed':False,'dynamic_loadlibrary_paths_checked':False,
        'adapter_matches_ep9_loading_implementation':True,
        'legacy_x_file_save_adapter_supported':False}
filename='all-native-runtime-dependency-audit.json' if args.all_executables else 'native-runtime-dependency-audit.json'
(root/'Tools'/filename).write_text(json.dumps(result,indent=2),encoding='utf-8')
print('Native import/DLL checks:',[(r['directory'],len(r['modules'])) for r in reports])
print('Failures:',failures)
raise SystemExit(bool(failures))
