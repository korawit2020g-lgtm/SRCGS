from pathlib import Path
import ast
import re
import struct
import sys
from cryptography.hazmat.primitives.ciphers import Cipher, algorithms, modes

root = Path(r'D:\srcgs\SourceGS64bit\Source')
definition = (root / 'SigmaCore/Encrypt/Rijndael.cpp').read_bytes().decode('cp949', errors='replace')
version_block = re.search(r'CRijndael::sm_Version\[[^\]]+\]\s*=\s*\{(.*?)\};', definition, re.S).group(1)
version_block = re.sub(r'//[^\r\n]*', '', version_block)
keys = [ast.literal_eval('"' + item + '"').encode('ascii') for item in re.findall(r'"((?:[^"\\]|\\.)*)"', version_block)]
length_block = re.search(r'CRijndael::sm_KeyLength\[[^\]]+\]\s*=\s*\{(.*?)\};', definition, re.S).group(1)
length_block = re.sub(r'//[^\r\n]*', '', length_block)
length_block = length_block.replace('DEFAULT_KEY_LENGTH', '32')
for size in (16, 24, 32):
    length_block = length_block.replace('KL' + str(size), str(size))
lengths = [int(item) for item in re.findall(r'\b(?:16|24|32)\b', length_block)]

def decode(file):
    raw = file.read_bytes()
    version = struct.unpack_from('<I', raw)[0]
    if version < 1 or version > len(keys) or len(raw[4:]) % 16:
        raise ValueError('Unexpected encrypted character definition format')
    size = lengths[version - 1]
    key = (keys[version - 1] * ((size + len(keys[version - 1]) - 1) // len(keys[version - 1])))[:size]
    decryptor = Cipher(algorithms.AES(key), modes.ECB()).decryptor()
    return decryptor.update(raw[4:]) + decryptor.finalize()

if __name__ == '__main__':
    clients = [Path(r'D:\srcgs\Client_Player_x64'), Path(r'D:\srcgs\Client EP9')]
    if '--compare-flags' in sys.argv:
        flag_sets = []
        for client in clients:
            text = decode(client / 'Data/GLogic/default.charclass').decode('cp949', errors='replace')
            flags = set()
            for line in text.splitlines():
                content = line.split('//', 1)[0].strip()
                if content:
                    flags.add(re.split(r'[\t ,{}\[\]()|"]+', content, maxsplit=1)[0])
            flag_sets.append(flags)
        print('GS-only flags:', len(flag_sets[0] - flag_sets[1]))
        print('\n'.join(sorted(flag_sets[0] - flag_sets[1])))
        print('Prototype-only flags:', len(flag_sets[1] - flag_sets[0]))
        print('\n'.join(sorted(flag_sets[1] - flag_sets[0])))
        raise SystemExit(0)

    for client in clients:
        plain = decode(client / 'Data/GLogic/default.charclass')
        print(client)
        for line in plain.decode('cp949', errors='replace').splitlines():
            if re.search(r'^(?:\s*)(?:wENABLE_NEW_CLASS|wLEVEL_FOR_ACTOR|strCLASS_INIT|strCHARCLASS\d+|szCharSkin\d+|strCHAR_SKIN|strCharSkin|strCHARCLASS|fCHAR_HEIGHT|(?:TRICKER|ETC|ACTOR)_[MW]\.)', line):
                print(line.split('//')[0].strip())
        rows = [line.split('//')[0].strip() for line in plain.decode('cp949', errors='replace').splitlines() if re.search(r'\.(?:chf|charclass|ini)', line, re.I)]
        print('Character definition references:')
        print('\n'.join(rows[:35]))
