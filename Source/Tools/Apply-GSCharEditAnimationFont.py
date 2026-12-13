"""Match SingleAnim's dialog font to CharEdit's character pane; retain backups."""
from pathlib import Path
from datetime import datetime
import ctypes as C
import hashlib
import json
import shutil
import struct

SOURCE = Path(__file__).resolve().parents[1]
EXE = Path(r'D:\srcgs\Client EP9\CharEdit.exe')
RC = SOURCE / 'CharEdit/CharEdit.rc'
TARGET = 141
REFERENCE = 168


def sha(data):
    return hashlib.sha256(data).hexdigest()


def pe_contents(data):
    pe = struct.unpack_from('<I', data, 60)[0]
    machine, count = struct.unpack_from('<HH', data, pe + 4)
    optional_size = struct.unpack_from('<H', data, pe + 20)[0]
    opt = pe + 24
    directories = opt + (96 if struct.unpack_from('<H', data, opt)[0] == 0x10b else 112)
    resource_rva = struct.unpack_from('<I', data, directories + 16)[0]
    sections = []
    for i in range(count):
        offset = opt + optional_size + 40 * i
        name = data[offset:offset + 8].rstrip(b'\0').decode('ascii')
        virtual_size, rva, raw_size, raw_offset = struct.unpack_from('<IIII', data, offset + 8)
        sections.append((name, rva, max(virtual_size, raw_size), raw_offset, raw_size))

    def file_offset(rva):
        for _, base, size, raw, _ in sections:
            if base <= rva < base + size:
                return raw + rva - base
        raise ValueError('Unmapped resource RVA')

    root = file_offset(resource_rva)
    resources = {}

    def walk(relative, path):
        directory = root + relative
        named, ids = struct.unpack_from('<HH', data, directory + 12)
        for i in range(named + ids):
            name, child = struct.unpack_from('<II', data, directory + 16 + i * 8)
            if name & 0x80000000:
                p = root + (name & 0x7fffffff)
                size = struct.unpack_from('<H', data, p)[0]
                name = data[p + 2:p + 2 + size * 2].decode('utf-16le')
            key = path + (name,)
            if child & 0x80000000:
                walk(child & 0x7fffffff, key)
            else:
                rva, size, codepage, _ = struct.unpack_from('<IIII', data, root + child)
                p = file_offset(rva)
                resources[key] = (codepage, data[p:p + size])

    walk(0, ())
    unchanged_sections = {name: data[raw:raw + size] for name, _, _, raw, size in sections if name != '.rsrc'}
    return machine, resources, unchanged_sections


def font_location(template):
    word = lambda p: struct.unpack_from('<H', template, p)[0]
    if word(0) != 1 or word(2) != 0xffff:
        raise ValueError('Expected extended dialog template')
    if not struct.unpack_from('<I', template, 12)[0] & 0x40:
        raise ValueError('Dialog has no font')
    p = 26
    for _ in range(3):
        first = word(p)
        p += 2
        if first == 0xffff:
            p += 2
        elif first:
            while word(p):
                p += 2
            p += 2
    end = p + 6
    while word(end):
        end += 2
    return p, end + 2


original = EXE.read_bytes()
rc_original = RC.read_bytes()
machine, resources, sections = pe_contents(original)
if machine != 0x14c:
    raise SystemExit('Expected the active legacy x86 CharEdit.exe')
changes = {}
fonts = []
for key, (codepage, template) in resources.items():
    if key[:2] != (5, TARGET):
        continue
    reference = resources[(5, REFERENCE, key[2])][1]
    p, end = font_location(template)
    q, reference_end = font_location(reference)
    old_font, new_font = template[p:end], reference[q:reference_end]
    if len(old_font) != len(new_font):
        raise SystemExit('Font replacement would change control alignment')
    modified = template[:p] + new_font + template[end:]
    if modified != template:
        changes[key] = (codepage, modified)
    def describe(font):
        point, weight, italic, charset = struct.unpack_from('<HHBB', font)
        return dict(point=point, weight=weight, italic=italic, charset=charset,
                    face=font[6:-2].decode('utf-16le'))
    fonts.append(dict(language=key[2], before=describe(old_font), after=describe(new_font)))
if not fonts:
    raise SystemExit('SingleAnim resource missing')
start = rc_original.index(b'IDD_DIALOG_ANIM DIALOGEX')
end = rc_original.index(b'BEGIN', start)
header = rc_original[start:end]
old = b'FONT 9, "\xb1\xbc\xb8\xb2", 0, 0, 0x1'
new = b'FONT 9, "\xb1\xbc\xb8\xb2", 400, 0, 0x0'
if old not in header:
    raise SystemExit('Unexpected source font; inspect before applying')
rc_modified = rc_original[:start] + header.replace(old, new, 1) + rc_original[end:]
if not changes:
    raise SystemExit('Active CharEdit font already matches the left pane')

backup = EXE.parent / 'Backups' / (datetime.now().strftime('%Y%m%d-%H%M%S') + '-charedit-animation-font')
backup.mkdir(parents=True, exist_ok=False)
shutil.copy2(EXE, backup / EXE.name)
shutil.copy2(RC, backup / RC.name)
staged = backup / 'CharEdit-font-updated.exe'
shutil.copy2(EXE, staged)
k = C.WinDLL('kernel32', use_last_error=True)
k.BeginUpdateResourceW.argtypes = [C.c_wchar_p, C.c_int]
k.BeginUpdateResourceW.restype = C.c_void_p
k.UpdateResourceW.argtypes = [C.c_void_p, C.c_void_p, C.c_void_p, C.c_ushort, C.c_void_p, C.c_uint]
k.UpdateResourceW.restype = C.c_int
k.EndUpdateResourceW.argtypes = [C.c_void_p, C.c_int]
k.EndUpdateResourceW.restype = C.c_int
handle = k.BeginUpdateResourceW(str(staged), False)
if not handle:
    raise C.WinError(C.get_last_error())
try:
    for (kind, rid, language), (_, template) in changes.items():
        buffer = C.create_string_buffer(template)
        if not k.UpdateResourceW(handle, kind, rid, language, buffer, len(template)):
            raise C.WinError(C.get_last_error())
except BaseException:
    k.EndUpdateResourceW(handle, True)
    raise
if not k.EndUpdateResourceW(handle, False):
    raise C.WinError(C.get_last_error())
modified = staged.read_bytes()
new_machine, new_resources, new_sections = pe_contents(modified)
expected = dict(resources)
expected.update(changes)
if new_machine != machine or new_resources != expected or new_sections != sections:
    raise SystemExit('Unexpected change outside the animation dialog font; deployment stopped')
if EXE.read_bytes() != original or RC.read_bytes() != rc_original:
    raise SystemExit('Files changed during preparation; deployment stopped')
shutil.copyfile(staged, EXE)
RC.write_bytes(rc_modified)
report = dict(updated_at=datetime.now().isoformat(), executable=str(EXE), source=str(RC),
              backup=str(backup), font_changes=fonts, executable_before_sha256=sha(original),
              executable_after_sha256=sha(modified), source_before_sha256=sha(rc_original),
              source_after_sha256=sha(rc_modified), changed_dialog_resource_ids=[TARGET],
              other_resources_preserved=True, code_and_other_sections_preserved=True,
              machine='x86', gui_verified=False, files_deleted=False)
(SOURCE / 'Tools/charedit-animation-font-status.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
print(json.dumps(report, ensure_ascii=True, indent=2))
