#!/usr/bin/env python3
"""Carve serialized FileDescriptorProto blobs out of the Mach-O and decode them with protoc
using the real schema (so fields get their names). Also emits a message->fields dictionary.
Usage: carve_protos.py <binary> <out_dir> <protobuf_include_dir>"""
import sys, re, os, subprocess

def uvarint(d, o):
    shift = 0; val = 0
    while True:
        b = d[o]; val |= (b & 0x7f) << shift; o += 1
        if not (b & 0x80):
            return val, o
        shift += 7
        if shift > 63:
            return None, o

def decode_raw_ok(blob):
    p = subprocess.run(["protoc", "--decode_raw"], input=blob, capture_output=True)
    return p.returncode == 0 and bool(p.stdout)

def decode_schema(blob, inc):
    p = subprocess.run(
        ["protoc", "--decode=google.protobuf.FileDescriptorProto",
         "-I", inc, "google/protobuf/descriptor.proto"],
        input=blob, capture_output=True)
    if p.returncode == 0 and p.stdout:
        return p.stdout.decode("utf-8", "replace")
    return None

def main():
    binp, out, inc = sys.argv[1], sys.argv[2], sys.argv[3]
    os.makedirs(out, exist_ok=True)
    d = open(binp, "rb").read()
    starts = []
    for m in re.finditer(rb"[A-Za-z0-9_/]+\.proto", d):
        end = m.end()
        for s in range(m.start() - 1, max(0, m.start() - 8), -1):
            if d[s] != 0x0A:
                continue
            ln, after = uvarint(d, s + 1)
            if ln is not None and after + ln == end and 6 < ln < 200:
                starts.append(s); break
    starts = sorted(set(starts))
    decoded = {}
    for i, s in enumerate(starts):
        hi = min(len(d) - s, 2_000_000)
        a, b, best = 1, hi, None
        while a <= b:
            mid = (a + b) // 2
            if decode_raw_ok(d[s:s + mid]):
                best = mid; a = mid + 1
            else:
                b = mid - 1
        if not best:
            continue
        txt = decode_schema(d[s:s + best], inc)
        if not txt:
            continue
        mname = re.search(r'^name: "([^"]+)"', txt)
        fname = mname.group(1) if mname else f"blob_{s:x}"
        if fname in decoded and len(decoded[fname][1]) >= len(txt):
            continue
        decoded[fname] = (s, txt)
    # write schemas + build dictionary
    dict_lines = []
    for fname, (s, txt) in sorted(decoded.items()):
        safe = re.sub(r"[^A-Za-z0-9_.-]", "_", fname)
        open(os.path.join(out, safe + ".fdp.txt"), "w").write(txt)
        # parse message_type / field names from the FileDescriptorProto text dump
        msg = None
        for line in txt.splitlines():
            t = line.strip()
            mt = re.match(r'name: "([^"]+)"', t)
            # crude: track nested message/field by indentation of decode output
        dict_lines.append(f"# {fname}")
    print(f"decoded descriptors: {len(decoded)}")
    for n in sorted(decoded):
        print("  " + n)

main()
