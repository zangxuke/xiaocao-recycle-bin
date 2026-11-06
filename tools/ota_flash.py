#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
回收箱控制板 OTA 升级上位机（PC 版，用来先于手机验证协议）。

用法：
    python ota_flash.py COM7 firmware.bin
    python ota_flash.py COM7 firmware.bin --baud 115200 --version 0x0101

依赖：pyserial（pip install pyserial）

流程与安卓端完全一致：
    PING -> BEGIN -> DATA... -> END -> JUMP
"""

import argparse
import re
import struct
import sys
import time
import zlib

try:
    import serial
except ImportError:
    sys.exit("缺少 pyserial，先执行：pip install pyserial")

HEAD0 = 0xAA
HEAD1 = 0x55

CMD_PING = 0x01
CMD_BEGIN = 0x02
CMD_DATA = 0x03
CMD_END = 0x04
CMD_JUMP = 0x05

ST_OK = 0x00
ST_TEXT = {
    0x00: "成功",
    0x01: "未知命令",
    0x02: "参数不合法",
    0x03: "Flash 擦写失败",
    0x04: "CRC 校验不通过",
    0x05: "还没收到 BEGIN",
    0x06: "偏移不合法",
}

# 与 bl_cfg.h 保持一致
BL_DATA_MAX = 124        # 单帧最大数据量（4 字节偏移 + 124 字节数据 = 128）
APP_MAX = 0xCC00         # 应用区 51KB


def crc16_ccitt(data: bytes) -> int:
    """CRC-16/CCITT-FALSE：多项式 0x1021，初值 0xFFFF，不反转，不异或。"""
    crc = 0xFFFF
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            if crc & 0x8000:
                crc = ((crc << 1) ^ 0x1021) & 0xFFFF
            else:
                crc = (crc << 1) & 0xFFFF
    return crc


def build_frame(cmd: int, seq: int, payload: bytes) -> bytes:
    """AA 55 | CMD | SEQ | LEN_L LEN_H | PAYLOAD | CRC_L CRC_H"""
    body = bytes([cmd, seq, len(payload) & 0xFF, (len(payload) >> 8) & 0xFF]) + payload
    crc = crc16_ccitt(body)
    return bytes([HEAD0, HEAD1]) + body + struct.pack("<H", crc)


class Board:
    """一块板子的升级会话。"""

    def __init__(self, port: str, baud: int, verbose: bool = True):
        self.ser = serial.Serial(port, baud, timeout=0.05)
        self.seq = 0
        self.verbose = verbose

    def close(self):
        self.ser.close()

    def _read_frame(self, timeout_s: float):
        """在超时内读一帧，返回 (cmd, seq, payload) 或 None。"""
        deadline = time.time() + timeout_s
        prev = -1
        while time.time() < deadline:
            b = self.ser.read(1)
            if not b:
                continue
            cur = b[0]
            if prev == HEAD0 and cur == HEAD1:
                break
            prev = cur
        else:
            return None

        def readn(n, t=0.3):
            buf = b""
            end = time.time() + t
            while len(buf) < n and time.time() < end:
                chunk = self.ser.read(n - len(buf))
                if chunk:
                    buf += chunk
            return buf

        head = readn(4)
        if len(head) != 4:
            return None
        cmd, seq, lo, hi = head
        length = lo | (hi << 8)
        if length > 256:
            return None
        payload = readn(length)
        tail = readn(2)
        if len(payload) != length or len(tail) != 2:
            return None

        crc_rx = struct.unpack("<H", tail)[0]
        if crc16_ccitt(head + payload) != crc_rx:
            return None
        return cmd, seq, payload

    def request(self, cmd: int, payload: bytes = b"", timeout_s: float = 1.0):
        """发一条命令并等应答，失败返回 None。"""
        self.seq = (self.seq + 1) & 0xFF
        seq = self.seq
        self.ser.reset_input_buffer()
        self.ser.write(build_frame(cmd, seq, payload))
        self.ser.flush()

        deadline = time.time() + timeout_s
        while time.time() < deadline:
            frame = self._read_frame(max(0.05, deadline - time.time()))
            if frame is None:
                continue
            rcmd, rseq, rpayload = frame
            if rcmd != (cmd | 0x80) or rseq != seq:
                continue
            return rpayload
        return None

    def ping(self, wait_s: float = 6.0) -> bool:
        """在 wait_s 秒内反复 PING，直到 Bootloader 应答。"""
        deadline = time.time() + wait_s
        tries = 0
        while time.time() < deadline:
            tries += 1
            resp = self.request(CMD_PING, timeout_s=0.3)
            if resp and len(resp) >= 5 and resp[0] == ST_OK:
                ver = resp[1] | (resp[2] << 8)
                maxlen = resp[3] | (resp[4] << 8)
                print(f"握手成功：Bootloader V{ver >> 8}.{ver & 0xFF:02d}，单帧最大 {maxlen} 字节")
                return True
            if tries % 5 == 0:
                print(".", end="", flush=True)
        return False


def list_ports() -> int:
    """列出本机串口，省得去设备管理器里找。"""
    import serial.tools.list_ports as lp

    ports = list(lp.comports())
    if not ports:
        print("没有找到任何串口。检查 USB 转串口线是否插好、驱动是否装好（CH340/CP210x/FT232）")
        return 1
    print(f"本机 {len(ports)} 个串口：")
    for p in ports:
        print(f"  {p.device:<8} {p.description}")
    print("\n用其中接板子的那个，例如：python ota_flash.py COM7 Objects/RecycleBin.bin")
    return 0


def enter_ota(port: str, baud: int = 115200, settle_s: float = 2.5) -> bool:
    """给正在跑应用的板子发 u900，让它写升级标志并软复位进 Bootloader。

    应用收到 u900 会先回应答，100ms 后 NVIC_SystemReset()。
    Bootloader 因为标志已置位，会停留等主机（BL_OTA_IDLE_MS=180s），后面升级窗口很宽。
    """
    print(f"向 {port} 发送升级命令 {{\"o\":\"u900\"}} ……")
    try:
        ser = serial.Serial(port, baud, timeout=0.2)
    except Exception as exc:
        print(f"  串口打不开：{exc}")
        return False
    try:
        time.sleep(0.1)
        ser.reset_input_buffer()
        ser.write(b'{"o":"u900"}')
        ser.flush()
        time.sleep(0.4)                 # 等应用应答
        reply = ser.read(256)
        if reply:
            text = reply.decode("latin-1", "replace").strip()
            print(f"  应用应答：{text}")
        else:
            print("  没收到应答。可能是：命令没被识别 / 板子已经在 Bootloader 里 / 串口选错了")
    finally:
        ser.close()

    print(f"  等待 {settle_s:.1f}s，让板子完成复位……")
    time.sleep(settle_s)
    return True


def probe(port: str, baud: int = 115200) -> int:
    """发一条应用认识的 JSON 命令，确认应用在跑（用来验证升级后跳转成功）。

    应用对 {"o":1103} 的正确应答是 {"o":1001,"d":{"dev_code":"...","v":"V2.0.x"}}。
    如果收到的只是原样回显 {"o":1103}，说明串口在自环（TX/RX 短接或接错线），
    这种情况以前会被误判成"应用正常"，所以这里必须校验应答内容。
    """
    print(f"向 {port} 发送 {{\"o\":1103}}，看应用有没有应答 ……")
    try:
        ser = serial.Serial(port, baud, timeout=0.2)
    except Exception as exc:
        print(f"  串口打不开：{exc}")
        return 1
    try:
        time.sleep(0.1)
        ser.reset_input_buffer()
        ser.write(b'{"o":1103}')
        ser.flush()
        time.sleep(0.6)                 # 等应用处理并回应答
        reply = ser.read(512)
    finally:
        ser.close()

    text = reply.decode("latin-1", "replace").strip() if reply else ""
    if text:
        print(f"  收到应答：{text}")

    compact = text.replace(" ", "")
    if '"o":1001' in compact and '"d"' in compact:
        found = re.search(r'"v"\s*:\s*"([^"]*)"', text)
        print(f"  应用在正常运行{('，版本 ' + found.group(1)) if found else ''}。")
        return 0

    if text:
        print("  这不是应用的应答。收到的是自己刚发出去的内容，说明串口在自环")
        print("  （TX/RX 被短接、或线接错了），也可能是选到了别的设备。换个口再试。")
        return 1

    print("  没有应答。可能：应用没跳转成功、板子还在 Bootloader、或者串口/接线不对。")
    return 1


def upgrade(port: str, bin_path: str, version: int, baud: int, wait_s: float = 6.0) -> int:
    image = open(bin_path, "rb").read()
    if not image:
        print("固件文件是空的")
        return 2
    if len(image) > APP_MAX:
        print(f"固件 {len(image)} 字节超过应用区 {APP_MAX} 字节，链接地址可能没改")
        return 2

    crc = zlib.crc32(image) & 0xFFFFFFFF
    print(f"固件 {bin_path}：{len(image)} 字节，CRC32 = 0x{crc:08X}")

    try:
        board = Board(port, baud)
    except Exception as exc:
        print(f"串口打不开：{exc}")
        print("先把 SSCOM 之类的串口工具关掉，它们会占住同一个口；再确认串口号。")
        return 1
    try:
        print("等待 Bootloader 应答……（最多 %.0f 秒）" % wait_s, end="", flush=True)
        ok = board.ping(wait_s)
        print()
        if not ok:
            print("握手失败，逐项排查：")
            print("  1. 板子里有没有 BootLoader？只烧应用、没烧 BootLoader.hex 时不会应答")
            print("  2. 板子是不是已经在跑应用？应用不应答 OTA 帧 —— 加 --enter-ota，或按一下复位键")
            print("  3. 串口号对不对？先用 --list 看，别选成蓝牙虚拟串口")
            print("  4. USB 转 485 的话，A/B 有没有接反、共地了没有")
            return 3

        resp = board.request(CMD_BEGIN, struct.pack("<III", len(image), crc, version))
        if not resp or resp[0] != ST_OK:
            print(f"BEGIN 失败：{ST_TEXT.get(resp[0] if resp else -1, '无应答')}")
            return 4

        offset = 0
        started = time.time()
        last_pct = -1
        while offset < len(image):
            chunk = image[offset:offset + BL_DATA_MAX]
            if len(chunk) % 4:                      # Bootloader 要求 4 字节对齐
                chunk += b"\xFF" * (4 - len(chunk) % 4)
            payload = struct.pack("<I", offset) + chunk

            acked = False
            for _ in range(5):
                resp = board.request(CMD_DATA, payload, timeout_s=1.0)
                if resp and resp[0] == ST_OK and len(resp) >= 5:
                    offset = struct.unpack("<I", resp[1:5])[0]
                    acked = True
                    break
                if resp:
                    print(f"\n偏移 0x{offset:04X} 写入失败：{ST_TEXT.get(resp[0], resp[0])}")
            if not acked:
                print(f"\n偏移 0x{offset:04X} 连续 5 次没有应答，放弃")
                return 5

            done = min(offset, len(image))
            pct = done * 100 // len(image)
            if pct != last_pct:                     # 只在百分比变化时刷新，避免刷屏
                last_pct = pct
                speed = done / max(0.001, time.time() - started) / 1024
                print(f"\r  进度 {pct:3d}%  {done}/{len(image)} 字节  {speed:.1f} KB/s",
                      end="", flush=True)

        print()
        resp = board.request(CMD_END, struct.pack("<II", len(image), crc), timeout_s=5.0)
        if not resp or resp[0] != ST_OK:
            print(f"END 失败：{ST_TEXT.get(resp[0] if resp else -1, '无应答')}")
            return 6
        print("校验通过，元数据已写入")

        board.request(CMD_JUMP, timeout_s=0.5)      # 板子自己也会跳，这条发不发都行
        print("升级完成，板子正在运行新固件")
        return 0
    finally:
        board.close()


def main():
    ap = argparse.ArgumentParser(
        description="回收箱控制板串口 OTA 升级（PC 版，用来先于手机验证协议）",
        epilog="示例：\n"
               "  python ota_flash.py --list\n"
               "  python ota_flash.py COM7 src/code_ota/Project/RecycleBin/MDK-ARM/Objects/RecycleBin.bin --enter-ota",
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    ap.add_argument("port", nargs="?", help="串口，例如 COM7 或 /dev/ttyUSB0")
    ap.add_argument("bin", nargs="?", help="应用固件 bin（Keil 输出 Objects/RecycleBin.bin）")
    ap.add_argument("--list", action="store_true", help="列出本机串口后退出")
    ap.add_argument("--probe", action="store_true",
                    help="只发一条应用命令，确认应用在跑（升级后验证跳转用），不升级")
    ap.add_argument("--enter-ota", action="store_true",
                    help="先向运行中的应用发 u900，让它复位进 Bootloader，然后再升级")
    ap.add_argument("--wait", type=float, default=6.0, help="握手最长等待秒数，默认 6")
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--version", default="0x0101", help="版本号，写进元数据，例如 0x0101")
    args = ap.parse_args()

    if args.list:
        sys.exit(list_ports())
    if not args.port:
        print("缺少串口参数。先查串口号，再接板子那个：")
        print("  python ota_flash.py --list")
        print("  python ota_flash.py COM40 --probe                (只探活，不用给固件)")
        print("  python ota_flash.py COM40 固件.bin --enter-ota    (正式升级)")
        sys.exit(2)
    if args.probe:
        sys.exit(probe(args.port, args.baud))
    if not args.bin:
        print("缺少固件 bin 路径。直接复制这条改串口号即可：")
        print(r"  python ota_flash.py %s src\code_ota\Project\RecycleBin\MDK-ARM\Objects\RecycleBin.bin --enter-ota" % args.port)
        sys.exit(2)

    if args.enter_ota:
        enter_ota(args.port, args.baud)

    sys.exit(upgrade(args.port, args.bin, int(args.version, 0), args.baud, args.wait))


if __name__ == "__main__":
    main()
