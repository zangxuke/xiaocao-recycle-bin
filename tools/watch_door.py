#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""实时显示柜门状态（u007），用来对照"门到底开着还是关着"。

用法：
    python watch_door.py COM40

一边跑一边用手扳门，屏幕上的 door 值会跟着变：
    door=0  ->  门关着（PB3 低电平）
    door=1  ->  门被打开（PB3 高电平）
值不变就说明传感器这一路没信号，跟代码无关。
"""

import sys
import time

import serial


def main() -> int:
    port = sys.argv[1] if len(sys.argv) > 1 else "COM40"
    try:
        ser = serial.Serial(port, 115200, timeout=0.2)
    except Exception as exc:
        print(f"串口打不开：{exc}")
        print("先把 SSCOM 之类的串口工具关掉，它们会占住同一个口。")
        return 1

    print(f"{port} 已连接，每 0.3 秒读一次门状态。现在去开关门，Ctrl+C 结束。")
    print("  门关着 -> door=0    门打开 -> door=1")
    print("-" * 56)

    last = None
    try:
        while True:
            ser.reset_input_buffer()
            ser.write(b'{"o":"u007"}')
            ser.flush()
            time.sleep(0.3)
            reply = ser.read(128).decode("latin-1", "replace")
            stamp = time.strftime("%H:%M:%S")

            if '"door"' in reply:
                value = reply.split('"door":')[1].split("}")[0].strip()
                changed = "" if value == last else "   <<< 变化"
                level = "高" if value == "1" else "低"
                print(f"{stamp}  door={value}  PB3={level}电平  "
                      f"{'门开着' if value == '1' else '门关着'}{changed}")
                last = value
            else:
                print(f"{stamp}  没有应答，固件没在跑？")
    except KeyboardInterrupt:
        print("\n结束。")
    finally:
        ser.close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
