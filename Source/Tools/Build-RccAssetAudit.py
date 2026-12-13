from pathlib import Path
import subprocess, sys
root = Path(__file__).resolve().parents[1]
source = (root/'Tools/Build-RccEntryExtract.py').read_text()
source = source.replace('RccExtractBuild', 'RccAssetAuditBuild').replace('RccEntryExtract', 'RccAssetAudit')
exec(compile(source, str(root/'Tools/Build-RccAssetAudit.py'), 'exec'))
