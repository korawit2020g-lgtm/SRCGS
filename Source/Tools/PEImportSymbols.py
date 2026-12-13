"""Read PE import/export names without loading or executing a module."""
import struct

def tables(path):
    data = path.read_bytes()
    pe = struct.unpack_from('<I', data, 60)[0]
    count = struct.unpack_from('<H', data, pe + 6)[0]
    opt = pe + 24
    wide = struct.unpack_from('<H', data, opt)[0] == 0x20b
    directory = opt + (112 if wide else 96)
    section = opt + struct.unpack_from('<H', data, pe + 20)[0]
    sections = [struct.unpack_from('<IIII', data, section + i * 40 + 8) for i in range(count)]
    def offset(rva):
        for size, virtual, raw_size, raw in sections:
            if virtual <= rva < virtual + max(size, raw_size):
                return raw + rva - virtual
        raise ValueError('Unmapped RVA')
    def string(rva):
        p = offset(rva)
        return data[p:data.index(b'\0', p)].decode('ascii')
    return data, directory, wide, offset, string

def imports(path):
    data, directory, wide, offset, string = tables(path)
    rva = struct.unpack_from('<I', data, directory + 8)[0]
    result = {}
    if not rva: return result
    cursor = offset(rva)
    width = 8 if wide else 4
    while any(data[cursor:cursor + 20]):
        lookup, _, _, name, first = struct.unpack_from('<IIIII', data, cursor)
        p = offset(lookup or first)
        symbols = []
        while True:
            entry = struct.unpack_from('<Q' if wide else '<I', data, p)[0]
            if not entry: break
            symbols.append('#' + str(entry & 0xffff) if entry & (1 << (width * 8 - 1)) else string(entry + 2))
            p += width
        result[string(name).lower()] = symbols
        cursor += 20
    return result

def exports(path):
    data, directory, _, offset, string = tables(path)
    rva = struct.unpack_from('<I', data, directory)[0]
    if not rva: return set()
    p = offset(rva)
    count = struct.unpack_from('<I', data, p + 24)[0]
    names = offset(struct.unpack_from('<I', data, p + 32)[0])
    return {string(struct.unpack_from('<I', data, names + i * 4)[0]) for i in range(count)}
