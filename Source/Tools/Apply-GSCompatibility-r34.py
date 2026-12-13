"""Use MFC's supported owner traversal in the supplied Toolkit implementation."""
from pathlib import Path
import importlib.util
import json
root = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('patcher', root / 'Tools/Apply-GSCompatibility.py')
p = importlib.util.module_from_spec(spec); spec.loader.exec_module(p)
p.BACKUP = root / 'Tools/Backups/20261004-compiler-compatibility-r34'
p.patch('=XtremeToolkitInclude/Common/XTPDrawHelpers.cpp', lambda text: p.replace(text,
    'while ((hWndT = AfxGetParentOwner(hWnd)) != NULL)',
    'while ((hWndT = (::GetWindowLongPtr(hWnd, GWL_STYLE) & WS_CHILD)\n\t\t? ::GetParent(hWnd) : ::GetWindow(hWnd, GW_OWNER)) != NULL)'))
(p.BACKUP / 'manifest.json').write_text(json.dumps(p.MANIFEST, indent=2), encoding='utf-8')
