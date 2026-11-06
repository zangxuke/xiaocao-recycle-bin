#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""把 Bootloader.hex 与 应用 RecycleBin.hex 合并成一个 Intel HEX。

用途：首次 SWD 烧录时只烧一个文件，避免「先 BL 后 App、地址填错」
     这一类人为失误，也避免用 Full Chip 擦除时漏掉某一半。

地址布局（芯片内实际地址）：
    0x08000000  Bootloader   4KB
    0x08001000  应用镜像      51KB
    0x0800DC00  元数据页      1KB（本工具不产生，由 OTA 写入）
    0x0800E000  参数区        8KB（本工具不产生，保留现场参数）

用法：
    python merge_hex.py                      # 用默认路径，输出 release/Firmware_All.hex
    python merge_hex.py BL.hex APP.hex OUT.hex
"""

import os
import sys

BASE = 0x08000000
# OTA 改造后的工程在 src/code_ota，老工程在 src/code，两个位置都认
BL_HEX = ("src/code_ota/Project/BootLoader/MDK-ARM/Objects/BootLoader.hex",
          "src/code/Project/BootLoader/MDK-ARM/Objects/BootLoader.hex")
APP_HEX = ("src/code_ota/Project/RecycleBin/MDK-ARM/Objects/RecycleBin.hex",
           "src/code/Project/RecycleBin/MDK-ARM/Objects/RecycleBin.hex")
OUT_HEX = "release/Firmware_All.hex"


def first_exist(root, cands):
    """候选路径里挑第一个存在的，都不存在时返回首个用于报错提示。"""
    for c in cands:
        p = os.path.join(root, c)
        if os.path.exists(p):
            return p
    return os.path.join(root, cands[0])


def read_hex(path):
    """解析 Intel HEX，返回 {地址: 字节}。支持 00/01/02/04/05 记录。"""
    mem = {}
    upper = 0
    with open(path, "r", encoding="ascii", errors="ignore") as f:
        for lineno, line in enumerate(f, 1):
            line = line.strip()
            if not line.startswith(":"):
                continue
            rec = bytes.fromhex(line[1:])
            if len(rec) < 5:
                raise ValueError("%s 第 %d 行记录过短" % (path, lineno))
            count = rec[0]
            addr = (rec[1] << 8) | rec[2]
            rtype = rec[3]
            data = rec[4:4 + count]
            # 校验和应为 0
            if sum(rec) & 0xFF:
                raise ValueError("%s 第 %d 行校验和错误" % (path, lineno))

            if rtype == 0x00:
                for i, b in enumerate(data):
                    mem[upper + addr + i] = b
            elif rtype == 0x01:
                break
            elif rtype == 0x02:
                upper = ((data[0] << 8) | data[1]) << 4
            elif rtype == 0x04:
                upper = ((data[0] << 8) | data[1]) << 16
            elif rtype == 0x03 or rtype == 0x05:
                pass  # 起始地址记录，合并时丢掉
    return mem


def write_hex(path, mem):
    """按地址升序输出，每行 16 字节，地址跨 64KB 时自动插 04 记录。"""
    addrs = sorted(mem)
    lines = []
    upper = None
    i = 0
    n = len(addrs)
    while i < n:
        start = addrs[i]
        # 连续段：地址相连，且不跨 16 字节边界对齐块
        chunk = [mem[start]]
        j = i + 1
        while (j < n and addrs[j] == addrs[j - 1] + 1
               and len(chunk) < 16 and (start + len(chunk)) % 16 != 0):
            chunk.append(mem[addrs[j]])
            j += 1

        hi = start >> 16
        if hi != upper:
            lines.append(make_record(0, 0x04, bytes([(hi >> 8) & 0xFF, hi & 0xFF])))
            upper = hi

        lines.append(make_record(start & 0xFFFF, 0x00, bytes(chunk)))
        i = j

    lines.append(":00000001FF")
    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    with open(path, "w", encoding="ascii", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    return len(lines)


def make_record(addr, rtype, data):
    rec = bytes([len(data), (addr >> 8) & 0xFF, addr & 0xFF, rtype]) + data
    return ":" + rec.hex().upper() + "%02X" % ((0x100 - (sum(rec) & 0xFF)) & 0xFF)


def main():
    root = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
    bl = sys.argv[1] if len(sys.argv) > 1 else first_exist(root, BL_HEX)
    app = sys.argv[2] if len(sys.argv) > 2 else first_exist(root, APP_HEX)
    out = sys.argv[3] if len(sys.argv) > 3 else os.path.join(root, OUT_HEX)

    for p in (bl, app):
        if not os.path.exists(p):
            print("找不到输入文件：%s" % p)
            return 2

    m_bl = read_hex(bl)
    m_app = read_hex(app)

    # 重叠检查：两块镜像不允许踩到同一地址
    overlap = set(m_bl) & set(m_app)
    if overlap:
        print("错误：BL 与 App 地址重叠 %d 字节，起始 0x%08X" % (len(overlap), min(overlap)))
        return 3

    if min(m_bl) < BASE:
        print("错误：BL 起始地址 0x%08X 低于 0x%08X" % (min(m_bl), BASE))
        return 3
    if min(m_app) < BASE + 0x1000:
        print("错误：应用起始地址 0x%08X 落在 Bootloader 区内（应 ≥ 0x%08X）"
              % (min(m_app), BASE + 0x1000))
        return 3

    merged = dict(m_bl)
    merged.update(m_app)
    lines = write_hex(out, merged)

    print("BL     : 0x%08X - 0x%08X  %6d 字节" % (min(m_bl), max(m_bl) + 1, len(m_bl)))
    print("App    : 0x%08X - 0x%08X  %6d 字节" % (min(m_app), max(m_app) + 1, len(m_app)))
    print("合并   : 0x%08X - 0x%08X  %6d 字节  %d 行" % (min(merged), max(merged) + 1, len(merged), lines))
    print("输出   : %s" % out)
    print()
    print("烧录时地址填 0x%08X（Keil 会自动按记录地址写，不用手填）" % BASE)

    # 自检：读回来比对
    back = read_hex(out)
    if back != merged:
        print("自检失败：合并结果回读不一致")
        return 4
    print("自检通过：回读 %d 字节与源文件完全一致" % len(back))
    return 0


if __name__ == "__main__":
    sys.exit(main())
