#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Animal Well 1.0.0.20 关键地址复现扫描（独立脚本，不依赖仓库其它临时文件）。

用法:
    D:\\Python\\python.exe scripts\\re_scan.py
依赖: pefile, capstone（pip install pefile capstone）。
"""
import hashlib
import os
import struct
import sys

import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_64

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.join(ROOT, 'Animal Well.exe')
EXPECT_SHA256 = '783CE715D09ADA0FAF116C5130BF768DCB3777624206D42C5AE3E6D115C84346'

SLOTS_PATTERN = '48 8B 05 ?? ?? ?? ?? 48 8B ?? ?? ?? ?? ?? 48 89 8C 1F EC 05 00 00'
SAVE_GAME_PATTERN = 'C7 82 80 54 07 00 01 00 00 00 48 81 C2 00 04 00 00'


def pattern_to_regex(p):
    import re
    parts = p.split()
    return re.compile(b''.join(b'.' if t == '??' else re.escape(bytes.fromhex(t)) for t in parts), re.DOTALL)


def find_all(data, pattern):
    rx = pattern_to_regex(pattern)
    out, i = [], 0
    while True:
        m = rx.search(data, i)
        if not m:
            break
        out.append(m.start())
        i = m.start() + 1
    return out


def main():
    data = open(EXE, 'rb').read()
    sha = hashlib.sha256(data).hexdigest().upper()
    print('file :', EXE)
    print('size :', len(data), 'sha256:', sha)
    print('sha ok:', sha == EXPECT_SHA256)
    pe = pefile.PE(EXE, fast_load=True)
    img = pe.OPTIONAL_HEADER.ImageBase
    print('image base:', hex(img), 'entry:', hex(img + pe.OPTIONAL_HEADER.AddressOfEntryPoint))
    for s in pe.sections:
        n = s.Name.rstrip(b'\0').decode(errors='ignore')
        print('  %-10s va=%#x vsize=%#x raw=%#x rsize=%#x ent=%.2f' % (
            n, s.VirtualAddress, s.Misc_VirtualSize, s.PointerToRawData, s.SizeOfRawData, s.get_entropy()))
    pd = pe.OPTIONAL_HEADER.DATA_DIRECTORY[3]
    pdata = pe.get_data(pd.VirtualAddress, pd.Size)
    print('pdata functions:', len(pdata) // 12)

    for label, pat in (('slots', SLOTS_PATTERN), ('save_game', SAVE_GAME_PATTERN)):
        hits = find_all(data, pat)
        print('%s pattern hits: %s' % (label, [hex(h) for h in hits]))
        for h in hits:
            # file offset -> VA（.text: raw 0x400 ~ va 0x1000）
            va = img + h - 0x400 + 0x1000
            print('   hit VA = %#x' % va)
            if label == 'slots':
                disp = struct.unpack_from('<i', data, h + 3)[0]
                g = va + 7 + disp
                print('   -> g_application_state global VA = %#x' % g)
            else:
                off = va & ~0xF
                while data[off - img + 0x400 - 0x1000 - 1] != 0xCC:
                    off -= 0x10
                print('   -> save_game function VA = %#x' % off)
                md = Cs(CS_ARCH_X86, CS_MODE_64)
                code = data[off - img + 0x400 - 0x1000: off - img + 0x400 - 0x1000 + 0x40]
                for i, ins in enumerate(md.disasm(code, off)):
                    print('      %#x: %s %s' % (ins.address, ins.mnemonic, ins.op_str))
                    if i > 12:
                        break
    return 0


if __name__ == '__main__':
    sys.exit(main())
