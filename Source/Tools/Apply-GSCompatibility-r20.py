"""Copy airborne state by constructing list nodes whose parameters are const."""
from pathlib import Path
import importlib.util
import json

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
p = importlib.util.module_from_spec(spec)
spec.loader.exec_module(p)
p.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r20'
p.patch('RanLogic/Character/GLCharData.h', lambda text: p.replace(text,
    '\tSAIRBORNE(void);', '''\tSAIRBORNE(void);
    SAIRBORNE& operator=(const SAIRBORNE& other)
    {
        if (this != &other)
        {
            // Element's immutable parameters are initialized by its copy ctor.
            // Construct replacement nodes rather than assigning const members.
            ElementList copied(other.listElement);
            listElement.swap(copied);
            fHeightCurrent = other.fHeightCurrent;
        }
        return *this;
    }'''))
(p.BACKUP / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')
print('Applied', len(p.MANIFEST), 'backed-up source patches')
