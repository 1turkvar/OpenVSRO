r"""Compares two PE files (exe / dll) section by section.

    python -I tools\compare_pe_sections.py <a.exe> <b.exe> [<a2> <b2> ...]
    python -I tools\compare_pe_sections.py --dirs <folder a> <folder b>   (every exe / dll of a)

For every section it prints the size and the number of differing bytes. The link time stamps -
the debug directory (its entries' time stamps and the CodeView record: PDB GUID, age and path)
and a DLL's export directory time stamp - are build artifacts: the bytes they cover are counted
apart ("stamps" column) and do not make a section differ. The headers (time stamp, checksum)
are reported the same way. Exit code 1 when a section differs
outside the debug directory, or the section tables differ.
"""
import os
import struct
import sys


def pe_layout(data):
    pe = struct.unpack_from('<I', data, 0x3C)[0]
    if data[pe:pe + 4] != b'PE\0\0':
        raise ValueError('not a PE file')
    nsec, opt_size = struct.unpack_from('<H12xH', data, pe + 6)
    opt = pe + 24
    magic = struct.unpack_from('<H', data, opt)[0]
    dirs = opt + (96 if magic == 0x10B else 112)
    ndirs = struct.unpack_from('<I', data, dirs - 4)[0]
    sections = []
    for k in range(nsec):
        off = opt + opt_size + 40 * k
        name = data[off:off + 8].rstrip(b'\0').decode('latin-1')
        vsize, va, rsize, raw = struct.unpack_from('<IIII', data, off + 8)
        sections.append((name, va, vsize, raw, rsize))
    debug_va, debug_size = (struct.unpack_from('<II', data, dirs + 8 * 6) if ndirs > 6
                            else (0, 0))
    export_va = struct.unpack_from('<I', data, dirs)[0] if ndirs else 0
    return (pe, sections, debug_va, debug_size, sections[0][3] if sections else len(data),
            export_va)


def rva_to_off(sections, rva):
    for name, va, vsize, raw, rsize in sections:
        if va <= rva < va + max(vsize, rsize):
            return raw + rva - va
    return None


def stamp_ranges(data, sections, debug_va, debug_size, export_va):
    """File ranges of the link time stamps: the debug directory, the data its entries point
    to (the CodeView record: PDB GUID, age, path) and the export directory's time stamp."""
    ranges = []
    off = rva_to_off(sections, export_va) if export_va else None
    if off is not None:
        ranges.append((off + 4, off + 8))
    off = rva_to_off(sections, debug_va) if debug_va else None
    if off is None:
        return ranges
    ranges.append((off, off + debug_size))
    for k in range(debug_size // 28):
        size, rva, ptr = struct.unpack_from('<III', data, off + 28 * k + 16)
        if ptr and size:
            ranges.append((ptr, ptr + size))
    return ranges


def compare(a_path, b_path):
    a = open(a_path, 'rb').read()
    b = open(b_path, 'rb').read()
    la, lb = pe_layout(a), pe_layout(b)
    sa, sb = la[1], lb[1]
    print('%s  vs  %s' % (a_path, b_path))
    if [(s[0], s[1], s[2], s[4]) for s in sa] != [(s[0], s[1], s[2], s[4]) for s in sb]:
        print('  the section tables differ')
        for s in sa:
            print('    a %-8s va %08X vsize %08X raw %08X' % (s[0], s[1], s[2], s[4]))
        for s in sb:
            print('    b %-8s va %08X vsize %08X raw %08X' % (s[0], s[1], s[2], s[4]))
        return False
    masked = set()
    for lo, hi in (stamp_ranges(a, sa, la[2], la[3], la[5]) +
                   stamp_ranges(b, sb, lb[2], lb[3], lb[5])):
        masked.update(range(lo, hi))
    ok = True
    print('  %-8s %10s %10s %8s  %s' % ('section', 'size', 'differ', 'stamps', 'result'))
    rows = [('headers', 0, la[4])] + [(s[0], s[3], s[4]) for s in sa]
    for name, raw, size in rows:
        diff = dbg = 0
        same = a[raw:raw + size] == b[raw:raw + size]
        for i in range(raw, raw + size) if not same else ():
            if a[i] != b[i]:
                if i in masked:
                    dbg += 1
                else:
                    diff += 1
        if name == 'headers':
            result = 'identical' if not diff and not dbg else 'time stamp / checksum'
        else:
            result = 'identical' if not diff and not dbg else (
                'only the time stamps / debug directory' if not diff else 'DIFFERENT')
            ok = ok and not diff
        print('  %-8s %10d %10d %8d  %s' % (name, size, diff, dbg, result))
    return ok


def main():
    args = sys.argv[1:]
    pairs = []
    if args[:1] == ['--dirs'] and len(args) == 3:
        for f in sorted(os.listdir(args[1])):
            if f.lower().endswith(('.exe', '.dll')):
                pairs.append((os.path.join(args[1], f), os.path.join(args[2], f)))
    elif args and len(args) % 2 == 0:
        pairs = list(zip(args[0::2], args[1::2]))
    else:
        sys.exit(__doc__)
    ok = True
    for a, b in pairs:
        if not os.path.exists(b):
            print('%s: missing' % b)
            ok = False
            continue
        ok = compare(a, b) and ok
    sys.exit(0 if ok else 1)


if __name__ == '__main__':
    main()
