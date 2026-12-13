from pathlib import Path
import re, zipfile,json,collections
root=Path(__file__).resolve().parents[1]
workspace=root.parents[1]
client=workspace/'Client_Player_x64'
audit=root/'Tools/GraphicsAssetAudit-20261006'
latest=max((client/'log').glob('LOG_*.csv'),key=lambda p:p.stat().st_mtime)
log=latest.read_bytes().decode('latin1')
names=sorted(set(re.findall(r'file open fail\s*:\s*([^\r\n]+)',log)))
index=collections.defaultdict(list)
for base in [client/'Data',workspace/'Client EP9/Data',Path(r'D:\srcuf-mobile\client ran mobile classic\Data')]:
    if not base.exists():continue
    for file in base.rglob('*'):
        if not file.is_file():continue
        index[file.name.lower()].append(str(file))
        if file.suffix.lower()=='.rcc':
            try:
                with zipfile.ZipFile(file) as z:
                    for entry in z.namelist():index[Path(entry.replace('\\','/')).name.lower()].append(str(file)+'::'+entry)
            except zipfile.BadZipFile:pass
rows=[{'name':name,'found_locations':index.get(Path(name.replace('\\','/')).name.lower(),[])} for name in names]
result={'log':str(latest),'logged_missing_unique':len(names),'names_with_available_source':sum(bool(r['found_locations']) for r in rows),'drm_cfg_names':sum('_drm_' in name.lower() for name in names),'files':rows}
(audit/'missing-files.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf8')
print(json.dumps({k:v for k,v in result.items() if k!='files'},ensure_ascii=False))
print(json.dumps(rows[:6],ensure_ascii=False,indent=2))
