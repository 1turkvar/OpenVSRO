r"""Compares two PE files (exe / dll) section by section.

    python -I tools\compare_pe_sections.py <a.exe> <b.exe> [<a2> <b2> ...]
    python -I tools\compare_pe_sections.py [--same X=Y ...] --dirs <folder a> <folder b>
        every exe / dll / lib below folder a against the same path below folder b

A .lib is compared member by member (names, then the data without the bytes two compiles of the
same source differ in anyway: time stamp, aux record padding, .debug$S - see obj_noise);
--same X=Y counts the string Y in b's objects as X (the output folder name the debug info of
an object contains, e.g. --same fnmk=fnjx).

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


def lib_members(data):
    """[(name, data)] of the object members of a .lib (ar archive), in archive order."""
    if not data.startswith(b'!<arch>\n'):
        raise ValueError('not a library')
    members, longnames, pos = [], b'', 8
    while pos + 60 <= len(data):
        name = data[pos:pos + 16].rstrip()
        size = int(data[pos + 48:pos + 58])
        body = data[pos + 60:pos + 60 + size]
        pos += 60 + size + (size & 1)
        if name == b'//':
            longnames = body
        elif name != b'/':
            if name.startswith(b'/'):
                off = int(name[1:])
                name = longnames[off:longnames.index(b'\0', off)]
            members.append((name.rstrip(b'/').decode('latin-1'), body))
    return members


BIGOBJ = bytes.fromhex('c7a1bad1eebaa94baf20faf66aa4dcb8')


def obj_noise(data):
    """The byte ranges of an object that differ between two compiles of the same source with the
    same command (cl 14.00 is not deterministic): the time stamp, the unused bytes of the section
    symbols' aux records (left uninitialized) and the CodeView debug info (.debug$S: the
    object's path and signature). Everything else - code, data, relocations, symbols - must be
    identical. A /GL object (anonymous header, LTCG intermediate code) only has its time stamp
    masked."""
    if data[:4] == b'\0\0\xff\xff':
        if data[12:28] != BIGOBJ:
            return [(8, 12)]
        nsec, symptr, nsym = struct.unpack_from('<III', data, 44)
        shdr, symsize, aux_noise, naux_at = 56, 20, (18, 20), 19
        noise = [(8, 12)]
    else:
        nsec, _, symptr, nsym = struct.unpack_from('<HIII', data, 2)
        nsec, shdr, symsize, aux_noise, naux_at = nsec, 20 + struct.unpack_from(
            '<H', data, 16)[0], 18, (15, 18), 17
        noise = [(4, 8)]
    for k in range(nsec):
        off = shdr + 40 * k
        if data[off:off + 8].rstrip(b'\0').startswith(b'.debug$S'):
            rsize, rptr = struct.unpack_from('<II', data, off + 16)
            noise.append((rptr, rptr + rsize))
    i = 0
    while i < nsym:
        sym = symptr + symsize * i
        naux = data[sym + naux_at]
        sclass = data[sym + naux_at - 1]
        for j in range(naux):      # the unused bytes of the aux records
            aux = sym + symsize * (1 + j)
            if symsize == 20:
                noise.append((aux + 18, aux + 20))
            elif sclass == 3:      # section definition
                noise.append((aux + aux_noise[0], aux + aux_noise[1]))
            elif sclass == 105:    # weak external
                noise.append((aux + 8, aux + 18))
        i += 1 + naux
    return noise


def compare_lib(a_path, b_path, same):
    """Member by member: the names, then the data without the bytes that differ between two
    compiles of the same source anyway (obj_noise). same: (bytes, bytes) pairs that count as
    equal (the two output folder names, which the objects' debug info names)."""
    ma = lib_members(open(a_path, 'rb').read())
    mb = lib_members(open(b_path, 'rb').read())
    for x, y in same:
        mb = [(n.replace(y.decode('latin-1'), x.decode('latin-1')), d) for n, d in mb]
    print('%s  vs  %s' % (a_path, b_path))
    if [m[0].lower() for m in ma] != [m[0].lower() for m in mb]:
        print('  the member lists differ')
        return False
    bad = 0
    for (name, da), (_, db) in zip(ma, mb):
        for x, y in same:
            db = db.replace(y, x)
        da, db = bytearray(da), bytearray(db)
        if len(da) == len(db):
            for lo, hi in obj_noise(da) + obj_noise(db):
                da[lo:hi] = db[lo:hi] = bytes(hi - lo)
        if da != db:
            bad += 1
            print('  DIFFERENT %s (%d of %d bytes)' % (name, sum(
                1 for i in range(min(len(da), len(db))) if da[i] != db[i]) + abs(len(da) - len(db)),
                len(da)))
    print('  %d members, %s' % (len(ma), 'identical' if not bad else '%d differ' % bad))
    return not bad


def main():
    args = sys.argv[1:]
    same = []
    while args[:1] == ['--same']:
        x, _, y = args[1].partition('=')
        same.append((x.encode('latin-1'), y.encode('latin-1')))
        args = args[2:]
    pairs = []
    if args[:1] == ['--dirs'] and len(args) == 3:
        for dirpath, _, names in os.walk(args[1]):
            for f in sorted(names):
                if f.lower().endswith(('.exe', '.dll', '.lib')):
                    a = os.path.join(dirpath, f)
                    rel = os.path.relpath(a, args[1])
                    if f.lower().endswith('.lib') and os.path.exists(a[:-4] + '.dll'):
                        continue   # a DLL's import library
                    pairs.append((a, os.path.join(args[2], rel)))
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
        if a.lower().endswith('.lib'):
            ok = compare_lib(a, b, same) and ok
        else:
            ok = compare(a, b) and ok
    sys.exit(0 if ok else 1)


if __name__ == '__main__':
    main()
