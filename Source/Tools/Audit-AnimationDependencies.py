from pathlib import Path
import struct,json,collections
root=Path(__file__).resolve().parents[1];workspace=root.parents[1]
audit=root/'Tools/GraphicsAssetAudit-20261006'
missing=json.loads((audit/'missing-files.json').read_text(encoding='utf8'))
player=workspace/'Client_Player_x64/Data'
reference=Path(r'D:\srcuf-mobile\client ran mobile classic\Data')
index={p.name.lower():p for p in reference.rglob('*') if p.is_file()}
existing={p.name.lower():p for p in player.rglob('*') if p.is_file()}
rows=[]
for row in missing['files']:
    if not row['name'].lower().endswith('.cfg'):continue
    source=index.get(row['name'].lower())
    if not source:continue
    data=source.read_bytes();ver=struct.unpack_from('<I',data,128)[0]
    if ver<=0x110:
        strings=[data[a:a+128].split(b'\0',1)[0].decode('latin1') for a in [132,260]]
        cfg=source.name;x=Path(strings[0]).with_suffix('.x').name;bin=Path(strings[0]).with_suffix('.bin').name;skeleton=strings[1]
    else:
        p=132;strings=[]
        for _ in range(4):
            n=struct.unpack_from('<I',data,p)[0];p+=4
            if not 0<n<=260:raise RuntimeError('Invalid animation string length: '+source.name)
            strings.append(data[p:p+n].rstrip(b'\0').decode('latin1'));p+=n
        cfg,x,bin,skeleton=strings
    dependencies=[]
    for kind,name in [('bin',bin),('skeleton',skeleton)]:
        file=existing.get(name.lower());ref=index.get(name.lower())
        dependencies.append({'kind':kind,'name':name,'player':str(file) if file else None,'reference':str(ref) if ref else None})
    rows.append({'file':source.name,'version':hex(ver),'source':str(source),'animation':x,'dependencies':dependencies})
result={'cfg_files':len(rows),'versions':dict(collections.Counter(r['version'] for r in rows)),'dependency_gaps':sum(not d['player'] for r in rows for d in r['dependencies']),'without_reference':sum(not d['player'] and not d['reference'] for r in rows for d in r['dependencies']),'files':rows}
(audit/'animation-dependencies.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf8')
print(json.dumps({k:v for k,v in result.items() if k!='files'},ensure_ascii=False))
print(json.dumps(rows[:3],ensure_ascii=False,indent=2))
