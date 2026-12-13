"""Preserve originals and let native Windows Lua read existing 32-bit chunks."""
from pathlib import Path
from datetime import datetime
import hashlib, json, shutil

root = Path(__file__).resolve().parents[1]
backup = root/'Tools/Backups'/(datetime.now().strftime('%Y%m%d-%H%M%S')+'-lua32-chunk-compat')
changes = {}
loader = root/'=LuaPlus/src/LuaPlus/src/lundump.c'
logic = root/'RanLogic/GLogicFile.cpp'
deploy = root/'Tools/Deploy-GSDirectXRuntimeClient.py'

def replace(data, old, new, count=1):
    old = old.replace(b'\n', b'\r\n')
    new = new.replace(b'\n', b'\r\n')
    if data.count(old) != count:
        raise SystemExit('Unexpected source; no files changed: '+repr(old[:70]))
    return data.replace(old, new)

data = loader.read_bytes()
data = replace(data, b' const char* name;\n', b' const char* name;\n#ifdef _WIN64\n int size_t_size; /* Serialized string length width, independent of host width. */\n#endif\n')
anchor = b'static TString* LoadString(LoadState* S)\n'
helper = b'''static size_t LoadSize(LoadState* S)
{
#ifdef _WIN64
 if (S->size_t_size==4)
 {
  unsigned int size32;
  LoadVar(S,size32);
  return (size_t)size32;
 }
#endif
 {
  size_t size;
  LoadVar(S,size);
  return size;
 }
}

'''
data = replace(data, anchor, helper+anchor)
data = replace(data, b' size_t size;\n LoadVar(S,size);\n if (size==0)', b' size_t size=LoadSize(S);\n if (size==0)', 2)
data = replace(data, b' IF (memcmp(h,s,LUAC_HEADERSIZE)!=0, "bad header");', b'''#ifdef _WIN64
 S->size_t_size=(unsigned char)s[8];
 /* Legacy Windows .luc files use 4-byte size_t; every other field must match. */
 if (S->size_t_size==4 && sizeof(size_t)==8) s[8]=h[8];
#endif
 IF (memcmp(h,s,LUAC_HEADERSIZE)!=0, "bad header");''')
changes[loader] = data
data = logic.read_bytes()
data = replace(data, b'                    "%1% file missing.(error 3257)",\n                    CountryFile));',
               b'                    "%1% could not be loaded (error 3257):\\n%2%",\n                    CountryFile, sc::lua_getError()));')
changes[logic] = data

# A previous deployment report identifies known client copies before the next build.
data = deploy.read_bytes()
# This Python helper is LF, unlike original C/C++ files.
old = b"status=json.loads((root/'Tools/core-x64-status.json').read_text())"
new = old+b"\nprevious_report=root/'Tools/client-directx-runtime-staging.json'\nprevious_copies={}\nif previous_report.exists():\n    previous_copies={str(Path(row['destination']).resolve()).lower():row['sha256']\n                     for row in json.loads(previous_report.read_text())['files']}"
if data.count(old)!=1:raise SystemExit('Unexpected deployment helper')
data=data.replace(old,new)
old=b"if value==row['sha256'] or (old.exists() and value==digest(old)):"
new=b"if value==row['sha256'] or (old.exists() and value==digest(old)) or value==previous_copies.get(str(dst.resolve()).lower()):"
if data.count(old)!=1:raise SystemExit('Unexpected deployment recognition')
changes[deploy]=data.replace(old,new)

def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
backup.mkdir(parents=True)
rows=[]
for path in changes:
    dest=backup/'sources'/path.relative_to(root)
    dest.parent.mkdir(parents=True,exist_ok=True)
    shutil.copy2(path,dest)
    rows.append({'path':str(path),'before_sha256':sha(path),'backup':str(dest)})
for path in (root/'_Bin/x64/Release').glob('*.exe'):
    if path.name in {'AgentServer.exe','FieldServer.exe','LoginServer.exe','SessionServer.exe','Game.exe','Emulator.exe'}:
        dest=backup/'executables'/path.name
        dest.parent.mkdir(exist_ok=True)
        shutil.copy2(path,dest)
diag=root/'Tools/LuaChunkDiagnostic/loader.exe'
if diag.exists():shutil.copy2(diag,backup/'lua-loader-before.exe')
country=Path(r'D:\srcgs\Client EP9\country.luc')
report={'created_at':datetime.now().isoformat(),'backup':str(backup),
        'country_file':str(country),'country_sha256':sha(country),
        'original_error':'bad header in precompiled chunk','files':rows,
        'x86_loader_behavior_changed':False}
for path,data in changes.items():path.write_bytes(data)
for row in rows:row['after_sha256']=sha(Path(row['path']))
(backup/'manifest.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
(root/'Tools/lua32-chunk-compat-origin.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('Lua compatibility patch saved; originals preserved:',backup)
