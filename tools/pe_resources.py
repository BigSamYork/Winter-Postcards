"""Read numeric RCDATA entries from a verified PE32+ executable without loading it."""
import struct


def raw_resources(data):
    def unpack(fmt, offset):
        size = struct.calcsize(fmt)
        if offset < 0 or offset + size > len(data):
            raise ValueError("Truncated PE structure")
        return struct.unpack_from(fmt, data, offset)

    pe, = unpack("<I", 0x3c)
    if data[:2] != b"MZ" or data[pe:pe+4] != b"PE\0\0":
        raise ValueError("Not a PE executable")
    sections, = unpack("<H", pe+6)
    optional_size, = unpack("<H", pe+20)
    optional = pe+24
    if optional_size < 136 or unpack("<H", optional)[0] != 0x20b or unpack("<I", optional+108)[0] < 3:
        raise ValueError("Missing PE32+ resource directory")
    root_rva, directory_size = unpack("<II", optional+128)
    ranges = []
    for i in range(sections):
        _, rva, size, offset = unpack("<IIII", optional+optional_size+40*i+8)
        if offset+size > len(data):
            raise ValueError("Truncated PE section")
        ranges.append((rva, size, offset))

    def file_offset(rva, size):
        for start, length, offset in ranges:
            if start <= rva and rva+size <= start+length:
                return offset+rva-start
        raise ValueError("Resource outside file-backed PE sections")

    root = file_offset(root_rva, directory_size)
    def descriptor(relative, size):
        if relative < 0 or relative+size > directory_size:
            raise ValueError("Resource metadata out of bounds")
        return root+relative

    def entries(relative):
        table = descriptor(relative, 16)
        named, numeric = unpack("<HH", table+12)
        descriptor(relative+16, (named+numeric)*8)
        return dict(unpack("<II", table+16+8*i) for i in range(named, named+numeric))

    def directory(entry):
        if not entry & 0x80000000:
            raise ValueError("Expected resource directory")
        return entry & 0x7fffffff

    types = entries(0)
    if 10 not in types:
        raise ValueError("No RCDATA section")
    result = {}
    for number, name_entry in entries(directory(types[10])).items():
        langs = entries(directory(name_entry))
        if len(langs) != 1:
            raise ValueError(f"Expected one language for resource {number}")
        leaf, = langs.values()
        rva, size = unpack("<II", descriptor(leaf, 16))
        if not size:
            raise ValueError(f"Empty resource {number}")
        result[number] = (file_offset(rva, size), size)
    return result
