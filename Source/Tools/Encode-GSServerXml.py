"""Encode plaintext database credentials for the existing GS XML reader.

Matches SigmaCore/Encrypt/DbEncrypt.cpp and RC5Encrypt.cpp: RC5-32/16,
ASCII MD5 key prefix, CBC IV 01, PKCS padding, uppercase hexadecimal.
Uses the project's database key, not the private RCC asset key.
Never prints credentials. Refuses to overwrite input or existing output.
"""
from pathlib import Path
import argparse
import hashlib
import re
import struct
import xml.etree.ElementTree as ET

MASK = 0xffffffff


def rol(value, count):
    count &= 31
    value &= MASK
    return ((value << count) | (value >> ((32 - count) & 31))) & MASK


def key_schedule(project):
    source = (project / 'SigmaCore/Encrypt/DbEncrypt.cpp').read_text(errors='replace')
    found = re.search(r'RC5EncryptA\(std::string\("([^"]+)"\)\)', source)
    if not found:
        raise ValueError('Cannot locate the existing GS database cipher key')
    key = hashlib.md5(found.group(1).encode('ascii')).hexdigest().encode('ascii')[:16]
    words = list(struct.unpack('<4I', key))
    table = [(0xb7e15163 + i * 0x9e3779b9) & MASK for i in range(34)]
    a = b = 0
    for h in range(102):
        i, j = h % 34, h % 4
        a = table[i] = rol(table[i] + a + b, 3)
        b = words[j] = rol(words[j] + a + b, a + b)
    return table


def encode(data, table):
    padding = 8 - len(data) % 8
    data += bytes([padding]) * padding
    previous = b'\x01' * 8
    output = b''
    for pos in range(0, len(data), 8):
        block = bytes(x ^ y for x, y in zip(data[pos:pos + 8], previous))
        a, b = struct.unpack('<2I', block)
        a, b = (a + table[0]) & MASK, (b + table[1]) & MASK
        for i in range(1, 17):
            a = (rol(a ^ b, b) + table[2 * i]) & MASK
            b = (rol(b ^ a, a) + table[2 * i + 1]) & MASK
        previous = struct.pack('<2I', a, b)
        output += previous
    return output.hex().upper()


def decode(encoded, table):
    data = bytes.fromhex(encoded)
    if not data or len(data) % 8:
        raise ValueError('Invalid database ciphertext size')
    previous = b'\x01' * 8
    output = b''
    for pos in range(0, len(data), 8):
        block = data[pos:pos + 8]
        a, b = struct.unpack('<2I', block)
        for i in range(16, 0, -1):
            b = rol(b - table[2 * i + 1], -a) ^ a
            a = rol(a - table[2 * i], -b) ^ b
        plain = struct.pack('<2I', (a - table[0]) & MASK, (b - table[1]) & MASK)
        output += bytes(x ^ y for x, y in zip(plain, previous))
        previous = block
    padding = output[-1]
    if not 1 <= padding <= 8 or output[-padding:] != bytes([padding]) * padding:
        raise ValueError('Invalid database ciphertext padding')
    return output[:-padding]


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('input', type=Path)
    ap.add_argument('output', type=Path)
    ap.add_argument('--plaintext', action='store_true', required=True,
                    help='Explicitly treat every database ID/PASSWORD as plaintext')
    args = ap.parse_args()
    if args.input.resolve() == args.output.resolve() or args.output.exists():
        raise SystemExit('Output must be a new file; input is never overwritten')
    if not args.output.resolve().is_relative_to(Path(r'D:\srcgs').resolve()):
        raise SystemExit('Output must be inside D:\\srcgs')
    project = Path(__file__).resolve().parent.parent
    table = key_schedule(project)
    tree = ET.parse(args.input, parser=ET.XMLParser(target=ET.TreeBuilder(insert_comments=True)))
    root = tree.getroot()
    if root.tag != 'RAN_SERVER':
        raise SystemExit('Expected a RAN_SERVER XML document')
    count = 0
    for db in root:
        if not isinstance(db.tag, str) or not db.tag.endswith('_DB'):
            continue
        for tag in ('ID', 'PASSWORD'):
            child = db.find(tag)
            if child is None or not child.text:
                raise SystemExit('Missing database credential: ' + db.tag + '/' + tag)
            # ASCII avoids changing the ANSI SQLConnect account interpretation.
            # A non-ASCII account requires choosing the server code page first.
            try:
                value = child.text.encode('ascii')
            except UnicodeEncodeError:
                raise SystemExit('Non-ASCII credential requires explicit server code-page handling')
            encoded = encode(value, table)
            if decode(encoded, table) != value:
                raise SystemExit('Credential conversion mismatch')
            child.text = encoded
            count += 1
    if not count:
        raise SystemExit('No database credential fields found')
    root.insert(0, ET.Comment(' ID/PASSWORD fields are GS DbEncrypt ciphertext. Do not replace them with plaintext. '))
    ET.indent(tree, space='  ')
    args.output.parent.mkdir(parents=True, exist_ok=True)
    tree.write(args.output, encoding='utf-8', xml_declaration=True)
    print('Created:', args.output)
    print('Database credential fields encoded:', count)
    print('Server and database connection were not started.')


if __name__ == '__main__':
    main()
