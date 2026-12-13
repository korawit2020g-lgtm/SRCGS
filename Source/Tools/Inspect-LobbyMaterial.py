from pathlib import Path
import struct
import subprocess

root = Path(__file__).resolve().parents[1]
asset = Path(r'D:\srcgs\Client_Player_x64\Data\visualmaterial\bz_building_colorup_001.vm')
data = asset.read_bytes()
print('Asset header:', [hex(struct.unpack_from('<I', data, n)[0]) for n in (128, 132, 140, 144)])
offset = 148 + struct.unpack_from('<I', data, 144)[0]
out = root/'Tools/ShaderCompilerDiagnostic/Lobby'
out.mkdir(exist_ok=True)
for kind in ('object', 'color', 'lightmap', 'skin', 'skinobject'):
    length = struct.unpack_from('<I', data, offset)[0]
    offset += 4
    shader = data[offset:offset+length].rstrip(b'\0')
    offset += length
    if length > len(data) or b'technique' not in shader:
        raise SystemExit('Unexpected shader layout')
    path = out/(asset.stem+'-'+kind+'.fx')
    path.write_bytes(shader)
    for mode in ('0', '1'):
        result = subprocess.run([str(out.parent/'probe.exe'), mode, str(path)], capture_output=True)
        (out/(path.stem+'-mode'+mode+'.log')).write_bytes(result.stdout+result.stderr)
        print(kind, 'compatibility='+mode, 'result='+str(result.returncode),
              result.stdout.decode(errors='replace').splitlines()[0])
