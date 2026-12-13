"""Include editors whose project folder differs from their EXE name."""
from pathlib import Path
import hashlib
import json
import re
import shutil

root = Path(__file__).resolve().parents[1]
report_path = root/'Tools/remaining-editor-usability-source.json'
report = json.loads(report_path.read_text())
backup = Path(report['backup'])
for name,folder in [('FileSystem','RanFileSystem'),('TextureTool','TexEncrypt'),('REditor','superpad')]:
    for path in (root/folder).glob('*.rc'):
        old = path.read_bytes()
        lines = old.splitlines(keepends=True)
        extended = True
        count = 0
        for i,line in enumerate(lines):
            decl = re.match(rb'^\w+\s+DIALOG(EX)?\b',line)
            if decl: extended = bool(decl[1])
            if line.startswith(b'FONT '):
                lines[i] = (b'FONT 8, "Tahoma", 400, 0, 0x1' if extended else b'FONT 8, "Tahoma"') + (b'\r\n' if line.endswith(b'\r\n') else b'\n')
                count += 1
        if count:
            dest = backup/path.relative_to(root)
            dest.parent.mkdir(parents=True,exist_ok=True)
            if dest.exists(): raise RuntimeError('Backup already exists')
            shutil.copy2(path,dest)
            new = b''.join(lines)
            path.write_bytes(new)
            report['source_files'].append(dict(path=str(path),before_sha256=hashlib.sha256(old).hexdigest(),after_sha256=hashlib.sha256(new).hexdigest()))
            report['font_counts'][str(path.relative_to(root))] = count
    report['targets'].append(name)
report['project_aliases'] = {'REditor':'RanEditor'}
report['source_folders'] = {'FileSystem':'RanFileSystem','TextureTool':'TexEncrypt','REditor':'superpad'}
report_path.write_text(json.dumps(report,indent=2),encoding='utf-8')
print('Added FileSystem, TextureTool and REditor; total font declarations:',sum(report['font_counts'].values()))
