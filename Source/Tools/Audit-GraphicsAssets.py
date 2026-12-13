from pathlib import Path
import struct, json, collections
root = Path(__file__).resolve().parents[1]
audit = root/'Tools/GraphicsAssetAudit-20261006'
results = {'archive_entries': {}, 'line2bone': [], 'effect_types': {}, 'parse_errors': []}
types = collections.Counter()
def u32(data, offset): return struct.unpack_from('<I', data, offset)[0]
for archive in ['effectchar', 'skinobject']:
    rows = [line.split('\t') for line in (audit/archive/'index.tsv').read_text().splitlines()]
    results['archive_entries'][archive] = len(rows)
    for leaf, name, length in rows:
        data = (audit/archive/leaf).read_bytes()
        hits = []
        if archive == 'effectchar':
            try:
                p=136
                slots=u32(data,132)
                is_array='.effskin_a' in name.lower()
                if not is_array: p=132;slots=1
                if slots > 32: raise ValueError('invalid slot count')
                for _ in range(slots):
                    present=u32(data,p) if is_array else 1
                    if is_array:p+=4
                    if not present: continue
                    piece=u32(data,p); count=u32(data,p+4);p+=8
                    for _ in range(count):
                        size=u32(data,p);p+=4
                        if size < 12 or p+size>len(data): raise ValueError('invalid effect block')
                        effect, version, prop_size=struct.unpack_from('<III',data,p)
                        types[(effect,version)] += 1
                        if effect == 27: hits.append((p, version, prop_size, size))
                        p+=size
                if p != len(data): raise ValueError('trailing bytes')
            except (ValueError,struct.error) as e: results['parse_errors'].append({'file':name,'reason':str(e)})
        elif name.lower().endswith('.cps'):
            for version in (0x101,0x102,0x103):
                signature=struct.pack('<III',27,version,232)
                p=0
                while True:
                    p=data.find(signature,p)
                    if p<0:break
                    hits.append((p,version,232,None));p+=12
        for offset, version, size, outer_size in hits:
            prop=data[offset+12:offset+12+size]
            texture_offset = {0x100:76,0x101:101}.get(version,104)
            textures=[prop[t:t+64].split(b'\0',1)[0].decode('latin1') for t in (texture_offset,texture_offset+64)]
            p=offset+12+size
            first_count=u32(data,p)
            def lines():
                global p
                count=u32(data,p);p+=4
                if count>4096:raise ValueError('invalid bone line count')
                ids=[struct.unpack_from('<II',data,p+i*8) for i in range(count)];p+=count*8
                return ids
            def bones():
                global p
                count=u32(data,p);p+=4
                if count>4096:raise ValueError('invalid bone name count')
                for _ in range(count):
                    length=u32(data,p);p+=4
                    if not 0<length<=260 or p+length>len(data) or data[p+length-1]!=0:raise ValueError('invalid bone name')
                    p+=length
                return count
            try:
                if version<=0x101:bone_count=bones();ids=lines()
                else:ids=lines();bone_count=bones()
                if any(i>=bone_count for pair in ids for i in pair):raise ValueError('bone index outside name list')
                if outer_size is not None and p!=offset+outer_size:raise ValueError('outer stream boundary mismatch')
                verified=True
            except (ValueError,struct.error) as e:
                verified=False;results['parse_errors'].append({'file':name,'reason':str(e)})
            results['line2bone'].append({'archive':archive,'file':name,'blob':leaf,'offset':offset,'version':hex(version),'property_bytes':size,'outer_effect_bytes':outer_size,'textures':textures,'first_following_count':first_count,'old_x64_following_count':u32(data,offset+12+({0x100:204,0x101:248}.get(version,240))),'bone_stream_verified':verified,'effect_end':p})
results['effect_types']={f'{typ}:{ver:#x}': count for (typ,ver),count in sorted(types.items())}
affected=[r for r in results['line2bone'] if r['version']!='0x100']
results['affected_line2bone']={'records':len(affected),'files':len(set(r['file'] for r in affected)),'verified_bone_streams':sum(r['bone_stream_verified'] for r in affected)}
(audit/'line2bone-fixtures.tsv').write_text(''.join(str(audit/r['archive']/r['blob'])+'\t'+str(r['offset'])+'\n' for r in affected),encoding='utf8')
(audit/'asset-inventory.json').write_text(json.dumps(results,ensure_ascii=False,indent=2),encoding='utf8')
print(json.dumps({'entries': results['archive_entries'], 'affected_line2bone':results['affected_line2bone'],'parse_error_count':len(results['parse_errors']),'parse_error_examples':results['parse_errors'][:3],'examples':affected[:2]},ensure_ascii=False,indent=2))
