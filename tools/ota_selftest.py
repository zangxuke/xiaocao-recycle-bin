#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
OTA 协议自测：用模拟板卡跑一遍完整升级，不需要硬件。

模拟板卡是按 bl_proto.c / bl_flash.c 的规则写的等价实现，
用来在没有实物的时候验证上位机（或安卓端）的帧、偏移、CRC、重发逻辑。

用法：
    python ota_selftest.py [固件.bin]
"""

import importlib.util
import os
import queue
import struct
import sys
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location("ota_flash", os.path.join(HERE, "ota_flash.py"))
ota = importlib.util.module_from_spec(spec)
sys.modules.setdefault("serial", type(sys)("serial"))
spec.loader.exec_module(ota)

APP_MAX = 0xCC00
PAGE = 1024


class MockBoard:
    """行为与 bootloader 一致：按需擦页、块可重发、END 时整包校验。"""

    def __init__(self):
        self.flash = bytearray(b"\xFF" * APP_MAX)
        self.meta = None
        self.active = False
        self.erased = 0
        self.last_off = 0xFFFFFFFF
        self.last_len = 0
        self.out = queue.Queue()
        self.jumped = False

    def _erase_to(self, end):
        while self.erased < end:
            self.flash[self.erased:self.erased + PAGE] = b"\xFF" * PAGE
            self.erased += PAGE

    def handle(self, cmd, seq, p):
        def reply(status, extra=b""):
            self.out.put(ota.build_frame(cmd | 0x80, seq, bytes([status]) + extra))

        if cmd == 0x01:
            reply(0, bytes([0x00, 0x01, ota.BL_DATA_MAX, 0x00]))
        elif cmd == 0x02:
            if len(p) < 12:
                return reply(0x02)
            size, crc, ver = struct.unpack("<III", p[:12])
            if size == 0 or size > APP_MAX:
                return reply(0x02)
            self.active, self.size, self.crc, self.ver = True, size, crc, ver
            self.meta = None
            self.erased = 0
            self.last_off, self.last_len = 0xFFFFFFFF, 0
            reply(0x00)
        elif cmd == 0x03:
            if len(p) < 5:
                return reply(0x02)
            off = struct.unpack("<I", p[:4])[0]
            dlen = len(p) - 4
            if not self.active:
                return reply(0x05, struct.pack("<I", off))
            if off % 4 or dlen % 4 or off + dlen > self.size:
                return reply(0x06, struct.pack("<I", off))
            if off == self.last_off and dlen == self.last_len:
                return reply(0x00, struct.pack("<I", off + dlen))
            if self.last_off != 0xFFFFFFFF and off < self.last_off:
                return reply(0x06, struct.pack("<I", self.last_off + self.last_len))
            self._erase_to(off + dlen)
            self.flash[off:off + dlen] = p[4:]
            self.last_off, self.last_len = off, dlen
            reply(0x00, struct.pack("<I", off + dlen))
        elif cmd == 0x04:
            size, crc = struct.unpack("<II", p[:8])
            if not self.active:
                return reply(0x05)
            if size != self.size or crc != self.crc:
                return reply(0x02)
            if (zlib.crc32(bytes(self.flash[:size])) & 0xFFFFFFFF) != crc:
                return reply(0x04)
            self.meta = ("FIMG", self.ver, size, crc, "VALID")
            self.active = False
            reply(0x00)
        elif cmd == 0x05:
            reply(0x00)
            self.jumped = True
        else:
            reply(0x01)


class FakeSerial:
    """把上位机写出的字节喂给模拟板卡，把他回的字节还给上位机。"""

    def __init__(self, board):
        self.board = board
        self.rx = b""

    def reset_input_buffer(self):
        self.rx = b""

    def flush(self):
        pass

    def close(self):
        pass

    def write(self, data):
        assert data[0] == 0xAA and data[1] == 0x55, "帧头错"
        cmd, seq = data[2], data[3]
        ln = data[4] | (data[5] << 8)
        body = data[2:6 + ln]
        crc = struct.unpack("<H", data[6 + ln:8 + ln])[0]
        assert ota.crc16_ccitt(body) == crc, "上位机 CRC16 算错"
        self.board.handle(cmd, seq, data[6:6 + ln])
        return len(data)

    def read(self, n=1):
        while len(self.rx) < n:
            try:
                self.rx += self.board.out.get(timeout=0.5)
            except queue.Empty:
                break
        out, self.rx = self.rx[:n], self.rx[n:]
        return out


def main():
    cands = [
        os.path.join(HERE, "..", "src", "code_ota", "Project", "RecycleBin",
                     "MDK-ARM", "Objects", "RecycleBin.bin"),
        os.path.join(HERE, "..", "src", "code", "Project", "RecycleBin",
                     "MDK-ARM", "Objects", "RecycleBin.bin"),
    ]
    default_bin = next((p for p in cands if os.path.exists(p)), cands[0])
    bin_path = sys.argv[1] if len(sys.argv) > 1 else default_bin

    board = MockBoard()
    ota.serial.Serial = lambda port, baud, timeout=0.05: FakeSerial(board)

    print("模拟板卡已就绪，开始升级", bin_path)
    rc = ota.upgrade("MOCK", bin_path, 0x0101, 115200)

    print()
    print("上位机返回码：", rc)
    print("板卡元数据：", board.meta)
    print("跳转标志：", board.jumped)
    print("烧进应用区前 8 字节：", board.flash[:8].hex(" "))
    ok = rc == 0 and board.meta is not None and board.jumped
    print("结果：", "PASS" if ok else "FAIL")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
