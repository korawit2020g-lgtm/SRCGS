"""Build the converted solution with VS2026 and a case-normalized environment."""
from pathlib import Path
import argparse
import hashlib
import os
import re
import subprocess
import shutil
from datetime import datetime

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument("--configuration", default="Release")
parser.add_argument("--target", default="Build")
parser.add_argument("--available", action="store_true", help="Build only the available Release x64 profile; defer projects with missing native SDKs.")
parser.add_argument("--dependencies", action="store_true", help="Build the separate converted GFx/DirectShow source-library solution.")
parser.add_argument("--sdk", action="store_true", help="Build the native JSONcpp/Toolkit source-library solution.")
parser.add_argument("--openssl", action="store_true", help="Build the matching OpenSSL 1.0.2j native Release libraries.")
parser.add_argument("--compile-only", action="store_true", help="Compile the named projects without linking or building project references.")
parser.add_argument("--no-dependencies", action="store_true", help="Build explicit named projects using libraries already built; skip optional project references.")
parser.add_argument("--verbose-libraries", action="store_true", help="Record archive-member selection with /VERBOSE and disable incremental linking for this diagnostic run.")
args = parser.parse_args()
if sum((args.sdk, args.dependencies, args.available)) > 1:
    raise SystemExit('Select one solution profile at a time.')
if args.available and (args.configuration != 'Release' or args.openssl):
    raise SystemExit('The available profile supports Release x64 only.')
if root != Path(r"D:\srcgs\SourceGS64bit\Source"):
    raise SystemExit("Unexpected source root")
if args.openssl:
    if args.configuration != 'Release' or args.target != 'Build' or args.sdk or args.dependencies or args.compile_only or args.verbose_libraries:
        raise SystemExit('OpenSSL build accepts only its native Release Build configuration.')
    import sys
    raise SystemExit(subprocess.run([sys.executable, str(root / 'Tools/Build-GSOpenSSL-x64.py')], cwd=root).returncode)
tool = Path(r"C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe")
target_label = args.target.replace(";", "-")
if len(target_label) > 80:
    target_label = 'projects-' + str(len(args.target.split(';'))) + '-' + hashlib.sha256(args.target.encode()).hexdigest()[:12]
log = root / "Tools" / ("build-" + ("verbose-lib-" if args.verbose_libraries else "") + ("compile-only-" if args.compile_only else "") + ("available-" if args.available else "dependencies-" if args.dependencies else "sdk-" if args.sdk else "") + target_label + "-" + args.configuration + "-x64.log")
solution = root / ("Smtm_2026_x64_Available.sln" if args.available else "NativeDependencies_2026_x64.sln" if args.dependencies else "NativeSDKs_2026_x64.sln" if args.sdk else "Smtm_2026_x64.sln")
target = args.target
if target in {'Clean', 'Rebuild'}:
    raise SystemExit('Clean/Rebuild disabled: preserve existing files; use incremental Build.')
if args.compile_only and target == 'Build':
    raise SystemExit('Compile-only requires explicit project names.')
if args.no_dependencies and target == 'Build':
    raise SystemExit('No-dependencies requires explicit project names.')
if log.exists():
    history = root / 'Tools' / 'BuildHistory'
    history.mkdir(exist_ok=True)
    shutil.copy2(log, history / (datetime.now().strftime('%Y%m%d-%H%M%S-%f-') + log.name))
build_inputs = [(solution, target)]
if target not in {'Build', 'Rebuild', 'Clean'}:
    solution_text = solution.read_text(encoding='utf-8')
    projects = re.findall(r'^Project\("[^"\r\n]+"\) = "([^"]+)", "([^"]+\.vcxproj)", "([^"]+)"', solution_text, re.M)
    build_inputs = []
    for name in target.split(';'):
        matching = [path for display, path, guid in projects if display == name]
        if len(matching) != 1:
            raise SystemExit('Unknown or ambiguous project target: ' + name)
        build_inputs.append((root / matching[0], 'Build'))
# The desktop process may provide both Path and PATH. .NET Framework MSBuild
# rejects that duplicate when launching CL; Windows keys are case-insensitive.
environment = {key.upper(): value for key, value in os.environ.items()}
if args.verbose_libraries:
    environment['_LINK_'] = '/VERBOSE /INCREMENTAL:NO'
exit_code = 0
for index, (build_input, build_target) in enumerate(build_inputs):
    command = [str(tool), str(build_input), "/t:" + build_target,
               "/p:SolutionDir=" + str(root) + "\\",
               "/p:Configuration=" + args.configuration, "/p:Platform=x64",
               "/p:PreferredToolArchitecture=x64", "/m:2", "/nr:false", "/noconsolelogger", "/fl",
               "/flp:logfile=" + str(log) + ";verbosity=normal" + (';append' if index else '')]
    if args.compile_only:
        command[2] = '/t:ClCompile'
        command.append('/p:BuildProjectReferences=false')
    elif args.no_dependencies:
        command.append('/p:BuildProjectReferences=false')
    result = subprocess.run(command, cwd=root, env=environment)
    exit_code = exit_code or result.returncode
# Stage only supplied matching native Release runtimes inside this workspace.
# This neither starts the application nor modifies any deployment directory.
if args.configuration == 'Release' and not args.compile_only and not args.sdk and not args.dependencies:
    import sys
    stage_result = subprocess.run([sys.executable, str(root / 'Tools/Stage-GSNativeRuntime.py')], cwd=root)
    exit_code = exit_code or stage_result.returncode
print("Log:", log)
raise SystemExit(exit_code)
