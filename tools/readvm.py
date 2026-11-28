#!/usr/bin/env python3
"""Read bytes at virtual addresses from a single-arch Mach-O (arm64 slice).
Usage: readvm.py <macho> <vmaddr_hex> <count> [<vmaddr_hex> <count> ...]"""
import sys, struct

def segments(d):
    magic = struct.unpack_from("<I", d, 0)[0]
    assert magic in (0xFEEDFACF,), hex(magic)
    ncmds = struct.unpack_from("<I", d, 16)[0]
    o = 32
    segs = []
    for _ in range(ncmds):
        cmd, cmdsize = struct.unpack_from("<II", d, o)
        if cmd == 0x19:  # LC_SEGMENT_64
            segname = d[o + 8:o + 24].split(b"\x00")[0].decode()
            vmaddr, vmsize, fileoff, filesize = struct.unpack_from("<QQQQ", d, o + 24)
            segs.append((segname, vmaddr, vmsize, fileoff, filesize))
        o += cmdsize
    return segs

def read(d, segs, vmaddr, n):
    for name, va, vs, fo, fs in segs:
        if va <= vmaddr < va + vs:
            off = fo + (vmaddr - va)
            return d[off:off + n]
    return None

def main():
    d = open(sys.argv[1], "rb").read()
    segs = segments(d)
    args = sys.argv[2:]
    for i in range(0, len(args), 2):
        va = int(args[i], 16); n = int(args[i + 1])
        b = read(d, segs, va, n)
        print(f"{va:#x}: " + (" ".join(f"{x:02x}" for x in b) if b else "<unmapped>"))

main()
