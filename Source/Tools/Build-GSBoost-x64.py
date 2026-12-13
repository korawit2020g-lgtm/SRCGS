"""Rebuild the existing Boost 1.56 sources in separate native x64 directories."""
from pathlib import Path
from datetime import datetime
import os
import subprocess

root = Path(__file__).resolve().parents[1]
boost = root.parent / 'RanThirdParty/boost_1_56'
log = root / 'Tools/BuildHistory' / (datetime.now().strftime('%Y%m%d-%H%M%S-%f') + '-boost-x64.log')
log.parent.mkdir(exist_ok=True)
command = [str(boost / 'b2.exe'), 'toolset=msvc-14.5', 'address-model=64', 'architecture=x86',
           'variant=release', 'link=static', 'runtime-link=shared', 'threading=multi',
           '--user-config=' + str(root / 'Tools/boost-v145-x64.jam'),
           '--build-dir=' + str(boost / 'build-v145-x64'),
           '--stagedir=' + str(boost / 'stage-v145-x64'), '--layout=versioned', '-j2',
           '--with-thread', '--with-system', '--with-date_time', '--with-chrono',
           '--with-regex', '--with-filesystem', '--with-atomic',
           '--with-random', '--with-serialization', '--with-signals', 'stage']
with log.open('w', encoding='utf-8') as output:
    result = subprocess.run(command, cwd=boost, env={k.upper(): v for k, v in os.environ.items()},
                            stdout=output, stderr=subprocess.STDOUT)
print('Log:', log)
raise SystemExit(result.returncode)
