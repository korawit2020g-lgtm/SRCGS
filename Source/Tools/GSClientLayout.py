"""Runtime directories after moving the x86 editing tools to the client root."""
from pathlib import Path
import json

CLIENT_ROOT = Path(r'D:\srcgs\Client EP9')

def native_client_directory():
    marker = Path(__file__).parent/'x86-editing-root-status.json'
    if marker.exists():
        layout = json.loads(marker.read_text(encoding='utf-8-sig'))
        directory = Path(layout['native_directory'])
        if directory != CLIENT_ROOT/'Native_x64' or not directory.is_dir():
            raise RuntimeError('Native client layout changed; inspect before deploying.')
        return directory
    return CLIENT_ROOT
