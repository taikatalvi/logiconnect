#!/usr/bin/env python3
"""Extract every embedded .proto schema from a protobuf-C++ Mach-O binary.

Generated protobuf C++ code keeps, for each .proto file, a static
`DescriptorTable` (symbol `_descriptor_table_<mangled file name>`) whose
fields include the size and a pointer to the serialized FileDescriptorProto
(`descriptor_table_protodef_<mangled file name>`). This script:

  1. parses the Mach-O symbol table to find all `_descriptor_table_*` structs
     (and the matching `descriptor_table_protodef_*` byte arrays),
  2. reads `size` and the `descriptor` pointer straight from the struct in the
     data segment (resolving dyld chained-fixup encoded pointers),
  3. parses each blob as google.protobuf.FileDescriptorProto,
  4. renders it back to .proto source text.

Usage:
    extract_protos.py <binary> <out_dir> [--raw]

--raw additionally writes the raw serialized blobs as <name>.pb.
Requires the `protobuf` Python package. Thin 64-bit Mach-O only (use
`lipo -thin arm64` on a universal binary first).
"""
import argparse
import os
import struct
import sys

from google.protobuf import descriptor_pb2

LC_SEGMENT_64 = 0x19
LC_SYMTAB = 0x2


# ---------------------------------------------------------------- Mach-O ---

class MachO:
    def __init__(self, data):
        self.d = data
        magic, = struct.unpack_from("<I", data, 0)
        if magic != 0xFEEDFACF:
            sys.exit("not a thin 64-bit little-endian Mach-O")
        ncmds, = struct.unpack_from("<I", data, 16)
        self.segments = []  # (vmaddr, vmsize, fileoff, filesize, name)
        self.symtab = None
        off = 32
        for _ in range(ncmds):
            cmd, size = struct.unpack_from("<II", data, off)
            if cmd == LC_SEGMENT_64:
                name = data[off + 8:off + 24].rstrip(b"\0").decode()
                vmaddr, vmsize, fileoff, filesize = struct.unpack_from("<QQQQ", data, off + 24)
                self.segments.append((vmaddr, vmsize, fileoff, filesize, name))
            elif cmd == LC_SYMTAB:
                self.symtab = struct.unpack_from("<IIII", data, off + 8)
            off += size
        text = [s for s in self.segments if s[4] == "__TEXT"]
        self.base = text[0][0] if text else 0x100000000

    def v2o(self, va):
        for vmaddr, vmsize, fileoff, filesize, _ in self.segments:
            if vmaddr <= va < vmaddr + filesize:
                return fileoff + (va - vmaddr)
        return None

    def symbols(self):
        symoff, nsyms, stroff, strsize = self.symtab
        out = {}
        for i in range(nsyms):
            strx, ntype, sect, desc, value = struct.unpack_from("<IBBHQ", self.d, symoff + i * 16)
            if ntype & 0xE0:  # skip stab entries
                continue
            end = self.d.index(b"\0", stroff + strx)
            out[self.d[stroff + strx:end].decode("latin-1")] = value
        return out

    def read_ptr(self, va):
        """Read a pointer, decoding dyld chained fixups (rebase) if present."""
        raw, = struct.unpack_from("<Q", self.d, self.v2o(va))
        if raw >> 36:  # chained fixup: low 36 bits hold the target offset/vmaddr
            target = raw & 0xFFFFFFFFF
            return target if target >= self.base else self.base + target
        return raw


# ------------------------------------------------------- blob extraction ---

def demangle_filename(mangled):
    """logi_2fprotocol_2fdevices_2eproto -> logi/protocol/devices.proto"""
    out, i = [], 0
    while i < len(mangled):
        if mangled[i] == "_" and i + 2 < len(mangled) and all(
                c in "0123456789abcdef" for c in mangled[i + 1:i + 3]):
            out.append(chr(int(mangled[i + 1:i + 3], 16)))
            i += 3
        else:
            out.append(mangled[i])
            i += 1
    return "".join(out)


def try_parse(blob):
    fd = descriptor_pb2.FileDescriptorProto()
    try:
        fd.ParseFromString(blob)
    except Exception:
        return None
    return fd if fd.name else None


def extract(mo):
    syms = mo.symbols()
    prefix = "_descriptor_table_"
    tables = sorted(k for k in syms if k.startswith(prefix)
                    and not k.startswith(prefix + "protodef_")
                    and not k.endswith("_deps") and not k.endswith("_once")
                    and "metadata_getter" not in k and "_getter" not in k)
    results = []
    for t in tables:
        mangled = t[len(prefix):]
        va = syms[t]
        off = mo.v2o(va)
        if off is None:
            print(f"[!] {t}: address not mapped", file=sys.stderr)
            continue
        # struct DescriptorTable { bool is_initialized; bool is_eager; int size;
        #                          const char* descriptor; const char* filename; ... }
        size, = struct.unpack_from("<i", mo.d, off + 4)
        dptr = mo.read_ptr(va + 8)
        pd_sym = "_descriptor_table_protodef_" + mangled
        if pd_sym in syms and syms[pd_sym] != dptr:
            print(f"[~] {t}: descriptor ptr {dptr:#x} != protodef {syms[pd_sym]:#x}; using protodef",
                  file=sys.stderr)
            dptr = syms[pd_sym]
        boff = mo.v2o(dptr)
        fd = try_parse(mo.d[boff:boff + size]) if boff is not None and 0 < size < 1 << 26 else None
        if fd is None:
            print(f"[!] {t}: failed to parse blob (size={size}, ptr={dptr:#x})", file=sys.stderr)
            continue
        expected = demangle_filename(mangled)
        if fd.name != expected:
            print(f"[~] {t}: name {fd.name!r} != expected {expected!r}", file=sys.stderr)
        results.append((fd, mo.d[boff:boff + size]))
    return results


# --------------------------------------------------------------- renderer ---

FD = descriptor_pb2.FieldDescriptorProto
SCALAR = {
    FD.TYPE_DOUBLE: "double", FD.TYPE_FLOAT: "float", FD.TYPE_INT64: "int64",
    FD.TYPE_UINT64: "uint64", FD.TYPE_INT32: "int32", FD.TYPE_FIXED64: "fixed64",
    FD.TYPE_FIXED32: "fixed32", FD.TYPE_BOOL: "bool", FD.TYPE_STRING: "string",
    FD.TYPE_BYTES: "bytes", FD.TYPE_UINT32: "uint32", FD.TYPE_SFIXED32: "sfixed32",
    FD.TYPE_SFIXED64: "sfixed64", FD.TYPE_SINT32: "sint32", FD.TYPE_SINT64: "sint64",
}
LABEL = {FD.LABEL_OPTIONAL: "optional", FD.LABEL_REQUIRED: "required",
         FD.LABEL_REPEATED: "repeated"}


def q(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def opt_value(v):
    if isinstance(v, bool):
        return "true" if v else "false"
    if isinstance(v, str):
        return q(v)
    return str(v)


def options_list(opts, skip=()):
    """Return [(name, value_text)] for the set, known option fields."""
    out = []
    if opts is None:
        return out
    for fdesc, val in opts.ListFields():
        if fdesc.name in skip or fdesc.name == "uninterpreted_option":
            continue
        repeated = getattr(fdesc, "is_repeated", None)
        if repeated is None:
            repeated = fdesc.label == fdesc.LABEL_REPEATED
        if repeated or fdesc.message_type is not None:
            out.append((fdesc.name, "/* complex option omitted */"))
            continue
        if fdesc.enum_type is not None:
            val = fdesc.enum_type.values_by_number[val].name
            out.append((fdesc.name, val))
        else:
            out.append((fdesc.name, opt_value(val)))
    # Custom options (extensions defined in other .proto files) survive only as
    # unknown fields; render them as raw tag numbers so nothing is silently lost.
    try:
        from google.protobuf import unknown_fields
        for uf in unknown_fields.UnknownFieldSet(opts):
            val = uf.data if not isinstance(uf.data, bytes) else q(uf.data.decode("latin-1"))
            out.append((f"/* unknown option #{uf.field_number} */ ({uf.field_number})", str(val)))
    except Exception:
        pass
    return out


class Renderer:
    def __init__(self, fd):
        self.fd = fd
        self.syntax = fd.syntax or "proto2"
        self.pkg = fd.package
        self.lines = []

    def emit(self, indent, text=""):
        self.lines.append(("  " * indent + text) if text else "")

    def tname(self, name):
        """Shorten a fully-qualified type name relative to the file package."""
        if name.startswith("."):
            name = name[1:]
            if self.pkg and name.startswith(self.pkg + "."):
                return name[len(self.pkg) + 1:]
            return "." + name if self.pkg else name
        return name

    def field_type(self, f):
        if f.type in (FD.TYPE_MESSAGE, FD.TYPE_ENUM, FD.TYPE_GROUP):
            return self.tname(f.type_name)
        return SCALAR[f.type]

    def field_opts(self, f):
        opts = []
        if f.HasField("default_value"):
            dv = f.default_value
            if f.type in (FD.TYPE_STRING, FD.TYPE_BYTES):
                dv = q(dv)
            opts.append(("default", dv))
        if f.HasField("json_name") and f.json_name != self.default_json(f.name):
            opts.append(("json_name", q(f.json_name)))
        opts += options_list(f.options if f.HasField("options") else None)
        if not opts:
            return ""
        return " [" + ", ".join(f"{k} = {v}" for k, v in opts) + "]"

    @staticmethod
    def default_json(name):
        parts = name.split("_")
        return parts[0] + "".join(p[:1].upper() + p[1:] for p in parts[1:])

    def label(self, f, in_oneof):
        if in_oneof:
            return ""
        if f.label == FD.LABEL_REPEATED:
            return "repeated "
        if f.label == FD.LABEL_REQUIRED:
            return "required "
        if self.syntax == "proto2":
            return "optional "
        if self.syntax == "proto3" and f.proto3_optional:
            return "optional "
        return ""

    def map_entry(self, msg, f):
        if f.label != FD.LABEL_REPEATED or f.type != FD.TYPE_MESSAGE:
            return None
        short = f.type_name.rsplit(".", 1)[-1]
        for n in msg.nested_type:
            if n.name == short and n.options.map_entry:
                return n
        return None

    def render_field(self, msg, f, indent, in_oneof=False):
        me = self.map_entry(msg, f) if msg is not None else None
        if me is not None:
            k = {x.number: x for x in me.field}
            t = f"map<{self.field_type(k[1])}, {self.field_type(k[2])}>"
            self.emit(indent, f"{t} {f.name} = {f.number}{self.field_opts(f)};")
            return
        ext = ""
        self.emit(indent, f"{self.label(f, in_oneof)}{self.field_type(f)} {f.name} = "
                          f"{f.number}{self.field_opts(f)};{ext}")

    def render_enum(self, e, indent):
        self.emit(indent, f"enum {e.name} {{")
        for k, v in options_list(e.options if e.HasField("options") else None):
            self.emit(indent + 1, f"option {k} = {v};")
        for v in e.value:
            vo = options_list(v.options if v.HasField("options") else None)
            os_ = " [" + ", ".join(f"{a} = {b}" for a, b in vo) + "]" if vo else ""
            self.emit(indent + 1, f"{v.name} = {v.number}{os_};")
        self.render_reserved(e, indent + 1)
        self.emit(indent, "}")

    def render_reserved(self, m, indent):
        rngs = []
        for r in m.reserved_range:
            end = r.end - 1 if isinstance(m, descriptor_pb2.DescriptorProto) else r.end
            rngs.append(str(r.start) if r.start == end else f"{r.start} to {end}")
        if rngs:
            self.emit(indent, "reserved " + ", ".join(rngs) + ";")
        if m.reserved_name:
            self.emit(indent, "reserved " + ", ".join(q(n) for n in m.reserved_name) + ";")

    def render_message(self, m, indent):
        self.emit(indent, f"message {m.name} {{")
        for k, v in options_list(m.options if m.HasField("options") else None):
            self.emit(indent + 1, f"option {k} = {v};")
        # Synthetic oneofs (proto3 optional) are rendered as plain optional fields.
        real_oneofs = set()
        for f in m.field:
            if f.HasField("oneof_index") and not f.proto3_optional:
                real_oneofs.add(f.oneof_index)
        done_oneofs = set()
        for f in m.field:
            if f.HasField("oneof_index") and f.oneof_index in real_oneofs:
                oi = f.oneof_index
                if oi in done_oneofs:
                    continue
                done_oneofs.add(oi)
                self.emit(indent + 1, f"oneof {m.oneof_decl[oi].name} {{")
                for g in m.field:
                    if g.HasField("oneof_index") and g.oneof_index == oi:
                        self.render_field(m, g, indent + 2, in_oneof=True)
                self.emit(indent + 1, "}")
            else:
                self.render_field(m, f, indent + 1)
        for r in m.extension_range:
            end = "max" if r.end >= 0x20000000 else str(r.end - 1)
            self.emit(indent + 1, f"extensions {r.start} to {end};")
        self.render_reserved(m, indent + 1)
        for n in m.nested_type:
            if n.options.map_entry:
                continue
            self.render_message(n, indent + 1)
        for e in m.enum_type:
            self.render_enum(e, indent + 1)
        self.render_extensions(m.extension, indent + 1)
        self.emit(indent, "}")

    def render_extensions(self, exts, indent):
        by_ext = {}
        for f in exts:
            by_ext.setdefault(f.extendee, []).append(f)
        for extendee, fs in by_ext.items():
            self.emit(indent, f"extend {self.tname(extendee)} {{")
            for f in fs:
                self.render_field(None, f, indent + 1)
            self.emit(indent, "}")

    def render(self):
        fd = self.fd
        self.emit(0, f"// Recovered from embedded FileDescriptorProto: {fd.name}")
        self.emit(0, f'syntax = "{self.syntax}";')
        self.emit(0)
        if fd.package:
            self.emit(0, f"package {fd.package};")
            self.emit(0)
        pub = set(fd.public_dependency)
        weak = set(fd.weak_dependency)
        for i, dep in enumerate(fd.dependency):
            kw = "public " if i in pub else "weak " if i in weak else ""
            self.emit(0, f"import {kw}{q(dep)};")
        if fd.dependency:
            self.emit(0)
        fo = options_list(fd.options if fd.HasField("options") else None)
        for k, v in fo:
            self.emit(0, f"option {k} = {v};")
        if fo:
            self.emit(0)
        for m in fd.message_type:
            self.render_message(m, 0)
            self.emit(0)
        for e in fd.enum_type:
            self.render_enum(e, 0)
            self.emit(0)
        for s in fd.service:
            self.emit(0, f"service {s.name} {{")
            for meth in s.method:
                ci = "stream " if meth.client_streaming else ""
                so = "stream " if meth.server_streaming else ""
                self.emit(1, f"rpc {meth.name}({ci}{self.tname(meth.input_type)}) returns "
                             f"({so}{self.tname(meth.output_type)});")
            self.emit(0, "}")
            self.emit(0)
        if fd.extension:
            self.render_extensions(fd.extension, 0)
            self.emit(0)
        return "\n".join(self.lines).rstrip() + "\n"


# ------------------------------------------------------------------- main ---

def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("binary")
    ap.add_argument("out_dir")
    ap.add_argument("--raw", action="store_true", help="also write raw .pb blobs")
    a = ap.parse_args()
    mo = MachO(open(a.binary, "rb").read())
    results = extract(mo)
    os.makedirs(a.out_dir, exist_ok=True)
    for fd, blob in results:
        path = os.path.join(a.out_dir, fd.name)  # keep directory layout for imports
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w") as fh:
            fh.write(Renderer(fd).render())
        if a.raw:
            with open(path[:-len(".proto")] + ".pb", "wb") as fh:
                fh.write(blob)
        nm = sum(1 for _ in fd.message_type)
        print(f"{fd.name}\tpackage={fd.package or '-'}\tmessages={nm}\t"
              f"enums={len(fd.enum_type)}\tservices={len(fd.service)}\tbytes={len(blob)}")
    print(f"# {len(results)} files written to {a.out_dir}", file=sys.stderr)


if __name__ == "__main__":
    main()
