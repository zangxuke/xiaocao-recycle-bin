#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
回收箱控制板 —— 防夹手(keep) 返回自动化测试

被测行为（固件 src/code/fw/host/json_seq.c -> Seq_DoorCycle）
------------------------------------------------------------------
关门过程中，防夹输入 PA15 变高（下拉输入，高电平有效）时：
  1) 立即反转（开门），并回  {"r":8001,"d":{"bin_no":1,"code":"keep"}}
  2) 反转走满 doorRunSec（默认 6s）后停机，
     并回  {"r":8001,"d":{"bin_no":1,"code":"ok"}}

关键：ok 不是"松手就发"，而是反转计时走满 doorRunSec 才发。
所以 keep -> ok 的间隔应约等于 doorRunSec。

串口参数：115200-8-N-1（固件 com_dma.h: LINKA_BAUD / LINKB_BAUD）
下位机回包不带换行，本脚本按花括号配对拆包。

用法：
    pip install pyserial
    python tools/test_anti_pinch.py --port COM3
    python tools/test_anti_pinch.py --port /dev/ttyUSB0 --door-run 6 --bin 1

运行到提示时，请在这段时间内触发防夹：
    - 用手/软物挡住正在关闭的闸门，或
    - 把 PA15 短到 3.3V（杜邦线 / 单片机给高电平脉冲）
"""

import argparse
import json
import sys
import threading
import time

try:
    import serial
except ImportError:
    sys.stderr.write("缺少 pyserial，请先执行: pip install pyserial\n")
    sys.exit(2)


class Board:
    """串口收发 + 事件队列。回包无换行，用花括号配对切分。"""

    def __init__(self, port, baud, log_path=None):
        self.ser = serial.Serial(port, baud, timeout=0.02)
        self.events = []          # (ts, obj)
        self.raw_log = []         # (ts, raw_text)
        self._lock = threading.Lock()
        self._stop = threading.Event()
        self._logfile = open(log_path, "w", encoding="utf-8") if log_path else None
        self._t = threading.Thread(target=self._reader, daemon=True)
        self._t.start()

    def _reader(self):
        buf = ""
        depth = 0
        start = 0
        while not self._stop.is_set():
            chunk = self.ser.read(512)
            if not chunk:
                continue
            text = chunk.decode("utf-8", errors="replace")
            for ch in text:
                buf += ch
                if ch == "{":
                    if depth == 0:
                        start = len(buf) - 1
                    depth += 1
                elif ch == "}":
                    depth -= 1
                    if depth == 0:
                        raw = buf[start:]
                        buf = ""
                        self._emit(raw)

    def _emit(self, raw):
        ts = time.time()
        try:
            obj = json.loads(raw)
        except json.JSONDecodeError:
            return
        with self._lock:
            self.events.append((ts, obj))
            self.raw_log.append((ts, raw))
        if self._logfile:
            self._logfile.write("%.3f  %s\n" % (ts, raw))
            self._logfile.flush()
        print("  << %.3f  %s" % (ts, raw))

    def send(self, obj_or_text):
        text = obj_or_text if isinstance(obj_or_text, str) else json.dumps(
            obj_or_text, separators=(",", ":"))
        print("  >> %s" % text)
        self.ser.write((text + "\r\n").encode("utf-8"))
        self.ser.flush()

    def wait_for(self, pred, timeout):
        """等待第一个满足 pred(obj) 的事件，返回 (ts, obj) 或 (None, None)。"""
        deadline = time.time() + timeout
        cursor = len(self.events)
        while time.time() < deadline:
            with self._lock:
                while cursor < len(self.events):
                    ts, obj = self.events[cursor]
                    cursor += 1
                    if pred(obj):
                        return ts, obj
            time.sleep(0.005)
        return None, None

    def close(self):
        self._stop.set()
        self._t.join(timeout=1.0)
        try:
            self.ser.close()
        finally:
            if self._logfile:
                self._logfile.close()


def is_motion(obj, bin_no, code):
    """判断是否为 8001 动作回包且 code 匹配（code 可为数字或字符串）。"""
    if obj.get("r") != 8001:
        return False
    d = obj.get("d")
    if not isinstance(d, dict):
        return False
    if d.get("bin_no") != bin_no:
        return False
    return d.get("code") == code


def is_manual(obj, bin_no):
    if obj.get("r") != 8001:
        return False
    d = obj.get("d")
    return isinstance(d, dict) and d.get("bin_no") == bin_no and d.get("man") == 1


def main():
    ap = argparse.ArgumentParser(description="回收箱控制板防夹手(keep)返回测试")
    ap.add_argument("--port", required=True, help="串口名，如 COM3 或 /dev/ttyUSB0")
    ap.add_argument("--baud", type=int, default=115200, help="波特率，默认 115200")
    ap.add_argument("--bin", type=int, default=1, help="桶号 bin_no，默认 1")
    ap.add_argument("--door-run", type=float, default=6.0,
                    help="闸门电机运行时间(秒)，须与固件 doorRunSec 一致，默认 6")
    ap.add_argument("--tolerance", type=float, default=1.5,
                    help="keep->ok 间隔容差(秒)，默认 ±1.5")
    ap.add_argument("--log", default="anti_pinch_%s.log" % time.strftime("%Y%m%d_%H%M%S"),
                    help="原始报文日志路径")
    args = ap.parse_args()

    print("=" * 68)
    print(" 防夹手测试  port=%s baud=%d bin_no=%d doorRunSec=%.1fs"
          % (args.port, args.baud, args.bin, args.door_run))
    print("=" * 68)

    board = Board(args.port, args.baud, args.log)
    results = []

    def record(name, ok, detail=""):
        results.append((name, ok, detail))
        print("  [%s] %s %s" % ("PASS" if ok else "FAIL", name, detail))

    try:
        # --- 0. 通信自检 ---
        print("\n[0] 设备查询 1103")
        board.send({"o": 1103})
        ts, obj = board.wait_for(lambda o: o.get("o") == 1001, 3.0)
        record("通信自检(1103->1001)", obj is not None,
               "" if obj is None else str(obj.get("d")))

        # --- 1. 开门 ---
        print("\n[1] 开门")
        board.send({"o": 8001, "d": {"bin_no": args.bin, "code": 1}})
        ts_ack, _ = board.wait_for(lambda o: is_motion(o, args.bin, 1), 2.0)
        record("开门受理回包 code=1", ts_ack is not None)

        ts_man, _ = board.wait_for(lambda o: is_manual(o, args.bin), 0.2)
        if ts_man:
            record("满溢未误报 man=1", False, "收到满溢禁开，请先确认桶未满/关闭满溢检测")
            return

        ts_open_ok, _ = board.wait_for(lambda o: is_motion(o, args.bin, "ok"),
                                       args.door_run + 5)
        record("开门到位回包 code=ok", ts_open_ok is not None,
               "" if ts_open_ok is None else "耗时 %.2fs" % (ts_open_ok - ts_ack))
        if ts_open_ok is None:
            return

        # --- 2. 关门 ---
        print("\n[2] 关门，并准备触发防夹")
        board.send({"o": 8001, "d": {"bin_no": args.bin, "code": 0}})
        ts_close_start, _ = board.wait_for(lambda o: is_motion(o, args.bin, 0), 2.0)
        record("关门受理回包 code=0", ts_close_start is not None)
        if ts_close_start is None:
            return

        print("\n" + "!" * 68)
        print(" >>> 现在请在 %.1f 秒内触发防夹：挡住闸门 或 把 PA15 拉到 3.3V <<<"
              % args.door_run)
        print("!" * 68)

        # --- 3. 等 keep ---
        ts_keep, _ = board.wait_for(lambda o: is_motion(o, args.bin, "keep"),
                                    args.door_run + 2.0)
        if ts_keep is None:
            record("防夹回包 code=keep", False,
                   "未收到 keep（检查 PA15 是否真的变高，或关门是否已结束）")
            return
        record("防夹回包 code=keep", True,
               "关门后 %.3fs 收到" % (ts_keep - ts_close_start))

        # --- 4. 等 ok，校验时序 ---
        ts_ok, _ = board.wait_for(lambda o: is_motion(o, args.bin, "ok"),
                                  args.door_run + 5.0)
        if ts_ok is None:
            record("反转到位回包 code=ok", False, "keep 之后未收到 ok")
            return
        gap = ts_ok - ts_keep
        ok_timing = abs(gap - args.door_run) <= args.tolerance
        record("keep->ok 间隔", ok_timing,
               "实测 %.2fs，期望 %.1fs ±%.1fs" % (gap, args.door_run, args.tolerance))

        # --- 5. 附加：确认 keep 只发一次 ---
        extra_keep = 0
        with board._lock:
            for ts, obj in board.events:
                if ts_keep < ts < ts_ok and is_motion(obj, args.bin, "keep"):
                    extra_keep += 1
        record("keep 不重复刷屏", extra_keep == 0, "额外 %d 条" % extra_keep)

    finally:
        board.close()

    print("\n" + "=" * 68)
    passed = sum(1 for _, ok, _ in results if ok)
    print(" 结果：%d/%d 通过" % (passed, len(results)))
    for name, ok, detail in results:
        print("   %-28s %s  %s" % (name, "OK " if ok else "NG ", detail))
    print(" 原始报文日志：%s" % args.log)
    print("=" * 68)
    sys.exit(0 if passed == len(results) else 1)


if __name__ == "__main__":
    main()
