"""Independent metadata and COFF architecture audit of the converted workspace."""
from pathlib import Path
import collections
import hashlib
import json
import re
import ntpath
import struct
import xml.etree.ElementTree as ET
import importlib.util

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('converter', ROOT / 'Tools/Convert-GSProjects.py')
converter = importlib.util.module_from_spec(spec)
spec.loader.exec_module(converter)
ns = {'m': converter.NS}


def machines(path):
    counts = collections.Counter()
    with path.open('rb') as stream:
        magic = stream.read(8)
        if magic != b'!<arch>\n':
            if magic[:2] == b'MZ':
                stream.seek(0x3c)
                offset = struct.unpack('<I', stream.read(4))[0]
                stream.seek(offset + 4)
                counts[hex(struct.unpack('<H', stream.read(2))[0])] += 1
            return dict(counts)
        while True:
            header = stream.read(60)
            if not header:
                break
            if len(header) != 60 or header[58:] != b'`\n':
                raise ValueError('Invalid archive member: ' + str(path))
            size = int(header[48:58])
            begin = stream.tell()
            prefix = stream.read(min(size, 12))
            if header[:16].strip() not in {b'/', b'//'} and len(prefix) >= 2:
                if prefix[:4] == b'\x00\x00\xff\xff' and len(prefix) >= 8:
                    machine = struct.unpack_from('<H', prefix, 6)[0]
                else:
                    machine = struct.unpack_from('<H', prefix)[0]
                if machine in {0x14c, 0x8664, 0xaa64}:
                    counts[hex(machine)] += 1
            stream.seek(begin + size + (size & 1))
    return dict(counts)


def main():
    inventory = json.loads((ROOT / 'Tools/conversion-inventory.json').read_text(encoding='utf-8'))
    solution = (ROOT / 'Smtm_2026_x64.sln').read_text(encoding='utf-8')
    failures, warnings, active_missing = [], [], []
    for entry in inventory:
        source_path = ROOT / entry['source']
        source = converter.read_xml(source_path)
        converted_path = ROOT / entry['converted']
        converted = ET.parse(converted_path).getroot()
        expected = {ntpath.normcase(ntpath.normpath(file.get('RelativePath')))
                    for file in source.findall('.//Files//File')}
        actual = [ntpath.normcase(ntpath.normpath(item.get('Include'))) for group in converted.findall('m:ItemGroup', ns)
                        for item in group if item.tag.split('}')[-1] not in {'ProjectConfiguration', 'ProjectReference'} and item.get('Include')]
        if expected != set(actual):
            failures.append(entry['project'] + ': source membership changed')
        if len(actual) != len(set(actual)):
            failures.append(entry['project'] + ': duplicate project file identity remains')
        if hashlib.sha256(source_path.read_bytes()).hexdigest() != entry['source_sha256']:
            failures.append(entry['project'] + ': original project metadata changed')
        for directory in ['IntDir', 'OutDir']:
            for node in converted.findall('.//m:' + directory, ns):
                if '\\x64\\' not in node.text:
                    failures.append(entry['project'] + ': non-isolated ' + directory)
        for item in converted.findall('.//m:ProjectConfiguration', ns):
            if not item.get('Include').endswith('|x64'):
                failures.append(entry['project'] + ': Win32 configuration remains')
        for node in converted.findall('.//m:TargetMachine', ns):
            if node.text != 'MachineX64':
                failures.append(entry['project'] + ': target machine is not x64')
        for node in converted.findall('.//m:AdditionalOptions', ns):
            if re.search(r'(?i)/MACHINE\s*:\s*(?:I386|X86)\b', node.text or ''):
                failures.append(entry['project'] + ': legacy x86 machine override remains')
        for ref in converted.findall('.//m:ProjectReference', ns):
            path = (converted_path.parent / ref.get('Include')).resolve()
            if not path.is_relative_to(ROOT) or not path.exists():
                failures.append(entry['project'] + ': invalid project reference ' + str(path))
        for file in source.findall('.//Files//File'):
            relative = file.get('RelativePath')
            if '$(' not in relative and not (source_path.parent / relative).exists():
                warnings.append(entry['project'] + ': already-missing source ' + relative)
        for item in converted.findall('m:ItemGroup/*', ns):
            tag = item.tag.split('}')[-1]
            relative = item.get('Include', '')
            if tag not in {'ClCompile', 'ResourceCompile', 'Midl', 'MASM', 'CustomBuild'} or '$(' in relative:
                continue
            excluded = any(child.text == 'true' and child.get('Condition') == converter.cond('Release')
                           for child in item.findall('m:ExcludedFromBuild', ns))
            if not excluded and not (converted_path.parent / relative).exists():
                active_missing.append({'project': entry['project'], 'file': relative, 'item_type': tag,
                                       'configuration': 'Release|x64'})
    if '.vcproj"' in solution or '|Win32' in solution:
        failures.append('Legacy project/platform mapping remains in new solution')
    architecture = []
    toolkit = ROOT.parent / 'XtremeToolKit/Lib/ToolkitPro1502vc90DS.lib'
    for path in [toolkit, *(ROOT.parent / 'RanThirdParty/boost_1_56/stage-v145-x64/lib').glob('*.lib'), *(ROOT.parent / 'RanThirdParty/GFx/stage-v145-x64').rglob('*.lib'), *(ROOT / '_Lib/x64').rglob('*.lib'), *(ROOT / '_Bin/x64').rglob('*.dll'), *(ROOT / '_Bin/x64').rglob('*.exe'), *(ROOT / '_Bin/x64').rglob('*.ocx')]:
        with path.open('rb') as stream:
            digest = hashlib.file_digest(stream, 'sha256').hexdigest()
        architecture.append({'path': str(path), 'machines': machines(path), 'sha256': digest})
        if path != toolkit and set(architecture[-1]['machines']) != {'0x8664'}:
            failures.append('Non-x64 or unrecognized native build output: ' + str(path))
    result = {'projects': len(inventory), 'source_files': sum(row['files'] for row in inventory),
              'unique_source_files': sum(row.get('unique_files', row['files']) for row in inventory),
              'duplicate_file_entries_merged': [dict(item, project=row['project'])
                                                for row in inventory for item in row.get('duplicate_file_entries_merged', [])],
              'metadata_failures': failures, 'baseline_missing_files': warnings,
              'active_missing_release_files': active_missing, 'architecture': architecture,
              'scope': str(ROOT.parent), 'references': [r'D:\srcuf x64\Tools\Convert-LegacyProjects.ps1',
                                                       r'D:\srcep9x64\X64_MIGRATION_STATUS.md']}
    (ROOT / 'Tools/conversion-validation.json').write_text(json.dumps(result, ensure_ascii=False, indent=2), encoding='utf-8')
    print(f"Projects: {len(inventory)}, source files: {result['source_files']}, failures: {len(failures)}, baseline missing files: {len(warnings)}")
    print(json.dumps(architecture, indent=2))
    for failure in failures:
        print('FAIL:', failure)
    raise SystemExit(1 if failures else 0)


if __name__ == '__main__':
    main()
