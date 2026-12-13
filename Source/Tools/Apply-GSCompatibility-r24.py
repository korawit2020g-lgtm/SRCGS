"""Finish FLAC native offsets and update the supplied PhysX allocator include."""
from pathlib import Path
import importlib.util
import json
import re

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
p = importlib.util.module_from_spec(spec)
spec.loader.exec_module(p)
outer = root / 'Tools/Backups/20261004-compiler-compatibility-r24'
p.BACKUP = outer / 'Source'

def patch(relative, transform):
    p.patch(relative, transform)
    (outer / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')

def metadata(text):
    text = p.replace(text,
        '#if _MSC_VER <= 1600 || defined __BORLANDC__ /* @@@ [2G limit] */',
        '#if defined(_MSC_VER)\n#define fseeko _fseeki64\n#define ftello _ftelli64\n#elif defined(__BORLANDC__)')
    end = text.index('#include "private/metadata.h"')
    typedef = '#if defined(_MSC_VER)\ntypedef __int64 FLAC__file_offset_t;\n#else\ntypedef off_t FLAC__file_offset_t;\n#endif\n'
    newline = '\r\n' if '\r\n' in text else '\n'
    return text[:end] + typedef.replace('\n', newline) + re.sub(r'\boff_t\b', 'FLAC__file_offset_t', text[end:])

patch('ThirdParty/libFLAC/metadata_iterators.c', metadata)
patch('../RanThirdParty/PhysX_3_2/Source/foundation/include/PsAllocator.h', lambda text:
      p.replace(text, '#include <typeinfo.h>', '#include <typeinfo>'))
print('Applied', len(p.MANIFEST), 'backed-up source patches')
