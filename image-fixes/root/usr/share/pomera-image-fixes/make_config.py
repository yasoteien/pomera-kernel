#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
# Copyright (C) 2026 yasoteien
#
# Mozc の設定（~/.config/mozc/config1.db）に、Ctrl+Space で日本語入力の入・切を足す（IMAGE_PLAN #27）。
# MS-IME の割り当て（Mozc 2.29 の ms-ime.tsv）を元に、半角/全角と同じ動きを Ctrl+Space にも付けた
# 自前の割り当て（CUSTOM）を書く。protobuf の部品を使わず、項目 41（session_keymap）と
# 42（custom_keymap_table）だけを足す・書き換える（ほかの項目はそのまま）。
#
#   make_config.py [--only-default] <ms-ime.tsv> <config1.db>     config1.db が無ければ新しく作る
#   --only-default: 今の割り当てが既定（MS-IME）の時だけ書く（ログインの時の自動の当て）
import os, sys

def varint(n):
    out = bytearray()
    while True:
        b = n & 0x7f; n >>= 7
        out.append(b | (0x80 if n else 0))
        if not n: return bytes(out)

def read_varint(b, i):
    n = s = 0
    while True:
        c = b[i]; i += 1; n |= (c & 0x7f) << s; s += 7
        if not c & 0x80: return n, i

def fields(b):
    i = 0
    while i < len(b):
        st = i; key, i = read_varint(b, i); f, wt = key >> 3, key & 7
        if wt == 0: _, i = read_varint(b, i)
        elif wt == 1: i += 8
        elif wt == 5: i += 4
        elif wt == 2: ln, i = read_varint(b, i); i += ln
        else: raise SystemExit(f"make_config.py: 読めない形（wire type {wt}）")
        yield f, b[st:i]

def keymap(tsv):
    rows = [l.rstrip('\n') for l in open(tsv, encoding='utf-8') if l.strip()]
    out = []
    for r in rows:
        st, key, cmd = r.split('\t')
        if key == 'Ctrl Space':
            continue                       # MS-IME の Ctrl Space（半角の空白）は入・切に置き換える
        out.append(r)
        if key == 'Hankaku/Zenkaku':
            out.append(f'{st}\tCtrl Space\t{cmd}')
    return ('\n'.join(out) + '\n').encode()

args = sys.argv[1:]
only_default = args[:1] == ['--only-default']
if only_default: args = args[1:]
tsv, db = args[0], args[1]
old = open(db, 'rb').read() if os.path.exists(db) else b''
if only_default:
    # 割り当てが既定（項目 41 が無い、または MSIME=2）の時だけ書く。CUSTOM・ATOK などは本人の選択なので触らない
    km_now = None
    for f, raw in fields(old):
        if f == 41:
            km_now, _ = read_varint(raw, 2)
    if km_now not in (None, 2):
        print(f"make_config.py: 割り当てが既定でない（{km_now}）ので変えない"); sys.exit(0)
body = b''.join(raw for f, raw in fields(old) if f not in (41, 42))
km = keymap(tsv)
body += varint(41 << 3 | 0) + varint(0)                    # session_keymap = CUSTOM
body += varint(42 << 3 | 2) + varint(len(km)) + km         # custom_keymap_table
tmp = db + '.new'
open(tmp, 'wb').write(body); os.replace(tmp, db)
print(f"make_config.py: {db} に Ctrl Space の入・切を書いた（{len(km)} バイトの割り当て）")
