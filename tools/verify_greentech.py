#!/usr/bin/env python3
"""Проверка смещений/сигнатуры Greentech x64 клиента для imm32.dll-стиллера.

Usage: python3 tools/verify_greentech.py /path/to/greentech.exe
"""
import hashlib
import struct
import sys

SIG = bytes.fromhex(
    "48 89 5c 24 10 48 89 74 24 18 48 89 7c 24 20 55 48 8d ac 24 "
    "f0 fe ff ff 48 81 ec 10 02 00 00"
)
EXPECTED_MD5 = "41999402c03b108e948b4bf051f6b81b"  # build from CDN 2026-12-16


def main():
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    data = open(sys.argv[1], "rb").read()
    md5 = hashlib.md5(data).hexdigest()
    print("size=%d md5=%s %s" % (len(data), md5,
          "MATCH" if md5 == EXPECTED_MD5 else "DIFFERENT_BUILD"))
    pos = 0
    hits = []
    while True:
        i = data.find(SIG, pos)
        if i < 0:
            break
        hits.append(i)
        pos = i + 1
    print("signature hits:", [hex(x) for x in hits])
    if len(hits) != 1:
        return 1

    pe = struct.unpack_from("<I", data, 0x3C)[0]
    n = struct.unpack_from("<H", data, pe + 6)[0]
    opt = struct.unpack_from("<H", data, pe + 20)[0]
    sec = pe + 24 + opt
    base = struct.unpack_from("<Q", data, pe + 24 + 24)[0]
    fn_rva = None
    for j in range(n):
        vsize, vaddr, rsize, rptr = struct.unpack_from("<IIII", data, sec + j * 40 + 8)
        if rptr <= hits[0] < rptr + rsize:
            fn_rva = vaddr + hits[0] - rptr
    print("function rva=0x%x va=0x%x" % (fn_rva, base + fn_rva))

    def resolve(delta, marker, disp_off, insn_len):
        b = data[hits[0] + delta:hits[0] + delta + 16]
        print("  delta 0x%x: %s" % (delta, b[:insn_len].hex(" ")))
        if b[:len(marker)] != marker:
            return None
        disp = struct.unpack_from("<i", b, disp_off)[0]
        return base + fn_rva + delta + insn_len + disp

    input_str = resolve(0x15C, b"\x48\x8d\x15", 3, 7)
    dialog_id = resolve(0x1B4, b"\x8b\x05", 2, 6)
    style = resolve(0x8B, b"\x8b\x0d", 2, 6)
    print("input_std_string=0x%x" % input_str)
    print("dialog_id_global=0x%x" % dialog_id)
    print("dialog_style_global=0x%x" % style)
    ok = (fn_rva == 0x2B14D0 and input_str == 0x14170BE90 and
          dialog_id == 0x141C2E1D4 and style == 0x141C2E1D0)
    print("RESULT:", "OK for current build" if ok else "MISMATCH")
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
