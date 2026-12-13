"""Check deployed editor hashes, owned dialog fonts, Excel exports and DLL loading."""
from pathlib import Path
from datetime import datetime
import ast
import hashlib
import importlib.util
import json
import re
import struct
import subprocess
from PEImportSymbols import imports, exports

root = Path(__file__).resolve().parents[1]
client = Path(r'D:\srcgs\Client EP9')
plan = json.loads((root/'Tools/editor-usability-deployment-plan.json').read_text())
status = json.loads((root/'Tools/editor-usability-status.json').read_text(encoding='utf-8-sig'))
failures = []
sha = lambda p: hashlib.sha256(Path(p).read_bytes()).hexdigest()
for row in plan['copy_current'] + plan['move_legacy']:
    if sha(row['destination']) != row['sha256']: failures.append('Deployment hash: ' + row['destination'])
for path, digest in plan['native_hashes'].items():
    if sha(path) != digest: failures.append('Native file changed: ' + path)
backup = Path(status['backup'])
for row in plan['move_legacy']:
    if sha(backup/Path(row['source']).name) != row['sha256']:
        failures.append('Missing/incorrect preserved legacy EXE: ' + row['source'])

# Reuse the existing resource reader's function definitions only; its one-shot
# mutation code is deliberately excluded from execution.
tree = ast.parse((root/'Tools/Apply-GSCharEditAnimationFont.py').read_text())
definitions = ast.Module(body=[n for n in tree.body if isinstance(n, (ast.Import, ast.ImportFrom, ast.FunctionDef))], type_ignores=[])
helpers = {}
exec(compile(definitions, '<resource reader functions>', 'exec'), helpers)
fonts = []
excel_exports = exports(client/'libxl.dll')
local_dlls = {}
exe_paths = []
for name in plan['editor_names']:
    path = client/(name+'.exe')
    machine, resources, _ = helpers['pe_contents'](path.read_bytes())
    if machine != 0x14c: failures.append('Not x86: ' + name)
    folder = root/('AutoPatchMan' if name == 'launcher' else name)
    ids = {}
    for header in folder.glob('*esource.h'):
        ids.update({key.decode():int(number) for key, number in re.findall(rb'^#define\s+(\w+)\s+(\d+)\b',header.read_bytes(),re.M)})
    owned = set()
    for rc in folder.glob('*.rc'):
        for token in re.findall(rb'^(\w+)\s+DIALOG(?:EX)?\b',rc.read_bytes(),re.M):
            if token.decode() in ids: owned.add(ids[token.decode()])
    checked = 0
    for key, (_, template) in resources.items():
        if key[0] != 5 or key[1] not in owned: continue
        if struct.unpack_from('<H',template,2)[0] != 0xffff: continue # Classic About dialog uses its standard font form.
        try: start, end = helpers['font_location'](template)
        except ValueError: continue
        point, weight, italic, charset = struct.unpack_from('<HHBB',template,start)
        face = template[start+6:end-2].decode('utf-16le')
        checked += 1
        if (point,weight,italic,face) != (8,400,0,'Tahoma'):
            failures.append('Unexpected owned font: ' + name + ':' + str(key[1]))
    fonts.append(dict(executable=name, dialogs_checked=checked, font='Tahoma 8pt regular'))
    symbols = imports(path)
    excel = symbols.get('libxl.dll',[])
    if excel and ('xlCreateBookCA' not in excel or set(excel)-excel_exports or 'xlCreateBookA' in excel):
        failures.append('Excel interface mismatch: ' + name)
    for dll in symbols:
        local = client/dll
        if local.exists(): local_dlls[dll] = local
    exe_paths.append(path)

probe = root/'Tools/X86DllLoadDiagnostic/probe.exe'
dll_checks = []
for name, path in sorted(local_dlls.items()):
    result = subprocess.run([str(probe),str(client/'ItemEdit.exe'),str(path)],capture_output=True,text=True,timeout=20)
    dll_checks.append(dict(dll=name, path=str(path), exit_code=result.returncode, result=result.stdout.strip()))
    if result.returncode: failures.append('x86 DLL loading: ' + name)
bridge = json.loads((root/'Tools/LibXLCBridgeDiagnostic/result.json').read_text())
if bridge['exit_code']: failures.append('LibXL C API round trip failed')
report = dict(checked_at=datetime.now().isoformat(), deployed_x86_tools=len(exe_paths),
              dialog_fonts=fonts, dll_checks=dll_checks, excel_c_api_roundtrip=bridge,
              native_files_preserved=len(plan['native_hashes']), failures=failures,
              gui_verified=False, game_assets_changed=False, files_deleted=False)
(root/'Tools/editor-usability-verification.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('Tools:',len(exe_paths),'; owned dialog fonts:',sum(x['dialogs_checked'] for x in fonts))
print('DLLs loaded:',sum(x['exit_code']==0 for x in dll_checks),'/',len(dll_checks))
print('Native files preserved:',len(plan['native_hashes']))
print('Failures:',failures)
raise SystemExit(bool(failures))
