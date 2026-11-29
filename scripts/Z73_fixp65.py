#!/usr/bin/env python3
"""把 init_p65.c 开头的注释块整体替换成纯 ASCII 注释（避免中文编码把注释结构弄坏）。"""
import sys

path = '/mnt/f/thor/work/dts-mainline/scripts/init_p65.c'
src = open(path, encoding='utf-8', errors='replace').read()

anchor = 'typedef unsigned long u64;'
idx = src.find(anchor)
assert idx > 0, 'anchor not found'

header = '''/*
 * Probe 65: self-rendered log screen (reliable channel)
 *
 *  - Never writes to the console (no fd 1 output).
 *  - Uses /dev/fb0 instead of /dev/mem: /dev/mem maps normal RAM as
 *    write-back (cached), so writes stay in the CPU cache and the display
 *    controller never sees them (verified: painting red still shows blue).
 *    /dev/fb0 is simpledrm's write-combining mapping, so writes are visible.
 *  - Reads /sys/class/graphics/fb0/{stride,virtual_size} for the real geometry,
 *    then lays out text as an 8x16 bitmap.
 *  - Does not panic; halts and lets the 30 min watchdog reset.
 */

'''
open(path, 'w', encoding='utf-8').write(header + src[idx:])
print('header replaced, new size', len(header + src[idx:]))