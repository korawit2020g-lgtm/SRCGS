"""One-time, backed-up insertion of native effect compiler compatibility flags."""
from pathlib import Path
from datetime import datetime
import re, json, hashlib, shutil
root = Path(__file__).resolve().parents[1]
engine = root/'EngineLib'
backup = root/'Tools/Backups'/(datetime.now().strftime('%Y%m%d-%H%M%S')+'-shader-compile-compat')
plans = []
for path in engine.rglob('*.cpp'):
    raw = path.read_bytes()
    code = raw.decode('latin1')
    # Keep byte positions while masking comments and literals for argument parsing.
    masked = re.sub(r'//[^\r\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'',
                    lambda m: ' '*len(m[0]), code, flags=re.S)
    edits = []
    for m in re.finditer(r'\bD3DXCreateEffect(?:FromFile[AW]?|FromResource[AW]?)?\s*\(', masked):
        start = m.end(); depth = 0; args = []; argstart = start
        for i in range(start, len(masked)):
            c = masked[i]
            if c in '([{': depth += 1
            elif c in ')]}':
                if c == ')' and depth == 0:
                    args.append((argstart, i)); break
                depth -= 1
            elif c == ',' and depth == 0:
                args.append((argstart, i)); argstart = i+1
        name = re.match(r'D3DXCreateEffect\w*', m[0])[0]
        index = 4 if 'FromFile' in name else 5
        expected = 8 if 'FromFile' in name else 9
        if len(args) != expected: raise SystemExit(f'Unexpected signature {path}: {m[0]}')
        a, b = args[index]
        while code[a].isspace(): a += 1
        while code[b-1].isspace(): b -= 1
        value = code[a:b]
        if 'GS_D3DXEffectFlags' in value: raise SystemExit('Already applied: '+str(path))
        edits.append((a, b, 'GS_D3DXEffectFlags('+value+')'))
    if not edits: continue
    updated = code
    for a, b, value in reversed(edits): updated = updated[:a]+value+updated[b:]
    newline = '\r\n' if '\r\n' in code else '\n'
    includes = list(re.finditer(r'^\s*#include[^\r\n]*', code, re.M))
    if not includes: raise SystemExit('Missing include: '+str(path))
    include = __import__('os').path.relpath(engine/'DxCommon9/ShaderCompileCompat.h', path.parent).replace('\\','/')
    first = includes[0]
    updated = updated[:first.end()]+newline+'#include "'+include+'"'+updated[first.end():]
    plans.append((path, raw, updated.encode('latin1'), len(edits)))
if not plans: raise SystemExit('No calls found')
backup.mkdir(parents=True)
rows = []
for path, before, after, count in plans:
    saved = backup/path.relative_to(root); saved.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(path, saved)
    rows.append({'path':str(path),'before_sha256':hashlib.sha256(before).hexdigest(),
                 'after_sha256':hashlib.sha256(after).hexdigest(),'calls':count,'backup':str(saved)})
binaries=[]
for folder in (root/'_Bin/x64/Release', Path(r'D:\srcgs\Client EP9')):
    for path in folder.glob('*.exe'):
        saved=backup/('client' if folder.name=='Client EP9' else 'source-binaries')/path.name
        saved.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(path,saved)
        binaries.append({'path':str(path),'sha256':hashlib.sha256(path.read_bytes()).hexdigest(),'backup':str(saved)})
for path, before, after, count in plans: path.write_bytes(after)
report={'created_at':datetime.now().isoformat(),'backup':str(backup),'files':rows,
        'executable_preimages':binaries,'flag':4096,'original_files_deleted':False}
(root/'Tools/shader-compile-compat-origin.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print('Patched files:',len(rows),'calls:',sum(r['calls'] for r in rows),'backup:',backup)
