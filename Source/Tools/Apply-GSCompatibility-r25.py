"""Keep libFLAC's existing public offset API while native I/O uses 64-bit offsets."""
from pathlib import Path
import importlib.util
import json

root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
p = importlib.util.module_from_spec(spec)
spec.loader.exec_module(p)
p.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r25'
p.patch('ThirdParty/libFLAC/metadata_iterators.c', lambda text: p.replace(text,
    'FLAC__file_offset_t FLAC__metadata_simple_iterator_get_block_offset',
    'off_t FLAC__metadata_simple_iterator_get_block_offset'))
(p.BACKUP / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')
print('Applied', len(p.MANIFEST), 'backed-up source patches')
