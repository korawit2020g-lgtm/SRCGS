"""Record the blocked GUI launch separately from successful build verification."""
from pathlib import Path
import json

root = Path(__file__).resolve().parents[1]
path = root / 'Tools/leveledit-usability-status.json'
report = json.loads(path.read_text())
report['gui_verified'] = False
report['gui_verification_note'] = 'Computer Use app approval timed out while launching the deployed LevelEdit.exe; startup and map editing have not been verified.'
path.write_text(json.dumps(report, indent=2), encoding='utf-8')
client = Path(r'D:\srcgs\Client EP9')
readme = client / '\u0e27\u0e34\u0e18\u0e35\u0e40\u0e1b\u0e34\u0e14\u0e40\u0e04\u0e23\u0e37\u0e48\u0e2d\u0e07\u0e21\u0e37\u0e2d.txt'
with readme.open('a', encoding='utf-8') as stream:
    stream.write('GUI check pending: Computer Use app approval timed out. Build/architecture/fonts/deployment checks passed; map editing/saving has not been tested.\n')
print('Recorded the GUI verification limitation.')
