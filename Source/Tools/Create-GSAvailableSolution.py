"""Create a Release x64 build profile for projects with available dependencies."""
from pathlib import Path
from datetime import datetime
import hashlib
import json
import re
import shutil
import uuid

root = Path(__file__).resolve().parents[1]
main = root / 'Smtm_2026_x64.sln'
output = root / 'Smtm_2026_x64_Available.sln'
manifest_path = root / 'Tools/available-x64-profile.json'
review = json.loads((root / 'Tools/link-dependency-review.json').read_text(encoding='utf-8'))
if review['non_link_error_diagnostics']:
    raise SystemExit('Resolve source/compiler errors before selecting available projects.')
source = main.read_bytes()
text = source.decode('utf-8-sig').replace('\r\n', '\n')
projects = re.findall(r'^Project\("[^"\n]+"\) = "([^"]+)", "([^"]+\.vcxproj)", "([^"]+)"', text, re.M)
failures = {row['project'] for row in review['diagnostics']}
excluded = []
for name, relative, guid in projects:
    if Path(relative.replace('\\', '/')).stem in failures:
        groups = sorted({row['group'] for row in review['diagnostics']
                         if row['project'] == Path(relative.replace('\\', '/')).stem
                         and row['group'] != 'Link summary'})
        excluded.append({'project': name, 'path': relative, 'guid': guid, 'requires': groups})
if len(excluded) != len(failures):
    raise SystemExit('Failed projects do not match the current solution.')
excluded_guids = {row['guid'] for row in excluded}
enabled_guids = set(re.findall(r'^\s*(\{[^}]+\})\.Release\|x64\.Build\.0\s*=', text, re.M))

def configurations(match):
    lines = [line for line in match[2].splitlines(True) if re.search(r'^\s*Release\|x64\s*=', line)]
    if len(lines) != 1:
        raise ValueError('Expected one Release x64 solution configuration')
    return match[1] + ''.join(lines) + match[3]

text = re.sub(r'(?ms)(GlobalSection\(SolutionConfigurationPlatforms\) = preSolution\n)(.*?)(\s*EndGlobalSection)', configurations, text)

def mappings(match):
    lines = []
    for line in match[2].splitlines(True):
        if '.Release|x64.' not in line:
            continue
        guid = re.search(r'\{[^}]+\}', line)[0]
        if guid in excluded_guids and '.Build.0' in line:
            continue
        lines.append(line)
    return match[1] + ''.join(lines) + match[3]

text = re.sub(r'(?ms)(GlobalSection\(ProjectConfigurationPlatforms\) = postSolution\n)(.*?)(\s*EndGlobalSection)', mappings, text)
profile_guid = '{' + str(uuid.uuid4()).upper() + '}'
if manifest_path.exists():
    previous = json.loads(manifest_path.read_text(encoding='utf-8'))
    if output.exists() and hashlib.sha256(output.read_bytes()).hexdigest() != previous['profile_sha256']:
        raise SystemExit('Available solution was edited externally; preserve it and review before refreshing.')
    profile_guid = previous['solution_guid']
text = re.sub(r'(\bSolutionGuid\s*=\s*)\{[^}]+\}', lambda m: m[1] + profile_guid, text)
data = text.replace('\n', '\r\n').encode('utf-8')
for path in (output, manifest_path):
    if path.exists():
        backup = root / 'Tools/Backups/20261004-available-profile' / (datetime.now().strftime('%H%M%S-%f-') + path.name)
        backup.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(path, backup)
output.write_bytes(data)
manifest = {
    'created_at': datetime.now().isoformat(), 'configuration': 'Release|x64',
    'solution': str(output), 'solution_guid': profile_guid,
    'profile_sha256': hashlib.sha256(data).hexdigest(),
    'full_solution': str(main), 'full_solution_sha256': hashlib.sha256(source).hexdigest(),
    'source_projects_retained': len(projects),
    'selected_projects': [name for name, path, guid in projects if guid in enabled_guids - excluded_guids],
    'excluded_projects': excluded, 'full_suite_complete': False,
    'source_features_changed': False,
    'description': 'Excluded projects stay visible; only their automatic Release build selection is disabled. Original solution and project sources are unchanged.',
}
manifest_path.write_text(json.dumps(manifest, ensure_ascii=False, indent=2), encoding='utf-8')
if main.read_bytes() != source:
    raise SystemExit('Main solution changed during profile creation')
print(f'Available profile: {len(manifest["selected_projects"])} selected, {len(excluded)} deferred, {len(projects)} retained.')
print(output)
