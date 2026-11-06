#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
不用 Gradle 打 Android APK。

为什么不用 Gradle：本机只有 JRE 8、没有 Android Studio，装一套 Gradle + AGP
要下好几个 G。这里直接用 build-tools 里的 aapt2 / d8 / apksigner，
用 kotlinc 直接编 Kotlin，产出一个能装的 debug apk。

链路：
    aapt2 link  -> base.apk（清单 + 资源）
    kotlinc     -> classes（.class）
    d8          -> classes.dex（含 kotlin-stdlib 和 usb-serial 库）
    打包        -> 把 dex 塞进 base.apk
    zipalign    -> 4 字节对齐
    apksigner   -> v1+v2 签名

用法：
    python build_apk.py               # 默认输出到 build/OtaUpdater-debug.apk
    python build_apk.py --out x.apk

工具链默认在 ~/.workbuddy/cache/andtools，可用环境变量 ANDTOOLS 覆盖。
"""

import argparse
import os
import shutil
import subprocess
import sys
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
SRC_DIR = os.path.join(HERE, "ota")
MANIFEST = os.path.join(HERE, "AndroidManifest.xml")
BUILD_DIR = os.path.join(HERE, "build")

DEFAULT_ANDTOOLS = os.path.expanduser("~/.workbuddy/cache/andtools")

MIN_SDK = "21"
TARGET_SDK = "28"


def find_tools():
    root = os.environ.get("ANDTOOLS", DEFAULT_ANDTOOLS)
    if not os.path.isdir(root):
        sys.exit("找不到工具链目录：%s\n请设置环境变量 ANDTOOLS 指向解压后的目录" % root)

    def pick(*candidates):
        for c in candidates:
            p = os.path.join(root, c)
            if os.path.exists(p):
                return p
        return None

    bt = pick("bt/android-14", "bt/android-15")
    tools = {
        "root": root,
        "aapt2": os.path.join(bt, "aapt2.exe") if bt else None,
        "zipalign": os.path.join(bt, "zipalign.exe") if bt else None,
        "d8_jar": os.path.join(bt, "lib", "d8.jar") if bt else None,
        "apksigner_jar": os.path.join(bt, "lib", "apksigner.jar") if bt else None,
        "android_jar": pick("pf/android-35/android.jar", "pf/android-34/android.jar"),
        "kotlinc_jar": pick("kotlin-compiler.jar"),
        "trove_jar": pick("trove4j.jar"),
        "annotations_jar": pick("annotations.jar"),
        "stdlib_jar": pick("kotlin-stdlib.jar"),
        "usb_jar": pick("usb/classes.jar"),
        "java": pick("jdk-17.0.2/bin/java.exe", "jdk-17/bin/java.exe"),
        "keytool": pick("jdk-17.0.2/bin/keytool.exe", "jdk-17/bin/keytool.exe"),
        "jar": pick("jdk-17.0.2/bin/jar.exe", "jdk-17/bin/jar.exe"),
    }

    missing = [k for k, v in tools.items() if k != "root" and not v]
    if missing:
        sys.exit("工具链缺文件：%s" % ", ".join(missing))
    return tools


def run(cmd, desc, allow_fail=False):
    print("  [%s] %s" % (desc, os.path.basename(cmd[0])))
    r = subprocess.run(cmd, capture_output=True, text=True,
                       encoding="utf-8", errors="replace")
    out = (r.stdout or "") + (r.stderr or "")
    if r.returncode != 0 and not allow_fail:
        print(out.strip()[-3000:])
        sys.exit("失败：%s（退出码 %d）" % (desc, r.returncode))
    return r


def main():
    ap = argparse.ArgumentParser(description="不用 Gradle 编译板卡 OTA 升级 APK")
    ap.add_argument("--out", default=os.path.join(BUILD_DIR, "OtaUpdater-debug.apk"))
    ap.add_argument("--clean", action="store_true", help="先删掉 build 目录")
    args = ap.parse_args()

    t = find_tools()
    env = dict(os.environ)
    env["JAVA_HOME"] = os.path.dirname(os.path.dirname(t["java"]))
    env["PATH"] = os.path.dirname(t["java"]) + os.pathsep + env.get("PATH", "")

    if args.clean and os.path.isdir(BUILD_DIR):
        shutil.rmtree(BUILD_DIR)
    os.makedirs(BUILD_DIR, exist_ok=True)

    sources = sorted(
        os.path.join(SRC_DIR, f) for f in os.listdir(SRC_DIR) if f.endswith(".kt")
    )
    if not sources:
        sys.exit("源码目录里没有 .kt：%s" % SRC_DIR)
    print("源码 %d 个：" % len(sources))
    for s in sources:
        print("   ", os.path.basename(s))

    # ---------------- 1. aapt2 link ----------------
    base_apk = os.path.join(BUILD_DIR, "base.apk")
    if os.path.exists(base_apk):
        os.remove(base_apk)
    print("\n1/6 生成资源包")
    run([
        t["aapt2"], "link",
        "-o", base_apk,
        "-I", t["android_jar"],
        "--manifest", MANIFEST,
        "--min-sdk-version", MIN_SDK,
        "--target-sdk-version", TARGET_SDK,
        "--version-code", "1",
        "--version-name", "1.0",
    ], "aapt2 link")

    # ---------------- 2. kotlinc ----------------
    classes_dir = os.path.join(BUILD_DIR, "classes")
    if os.path.isdir(classes_dir):
        shutil.rmtree(classes_dir)
    os.makedirs(classes_dir)
    print("\n2/6 编译 Kotlin")
    cp = os.pathsep.join([t["android_jar"], t["usb_jar"], t["stdlib_jar"]])
    run([
        t["java"], "-Xmx1g",
        "-cp", os.pathsep.join([t["kotlinc_jar"], t["stdlib_jar"], t["trove_jar"], t["annotations_jar"]]),
        "org.jetbrains.kotlin.cli.jvm.K2JVMCompiler",
        "-classpath", cp,
        "-jvm-target", "1.8",
        "-no-stdlib", "-no-reflect",
        "-d", classes_dir,
    ] + sources, "kotlinc")

    # d8 只认 .jar/.zip/.Class 文件，不认目录，所以先打成 jar
    classes_jar = os.path.join(BUILD_DIR, "app-classes.jar")
    if os.path.exists(classes_jar):
        os.remove(classes_jar)
    run([t["jar"], "cf", classes_jar, "-C", classes_dir, "."], "jar")

    # ---------------- 3. d8 ----------------
    dex_dir = os.path.join(BUILD_DIR, "dex")
    if os.path.isdir(dex_dir):
        shutil.rmtree(dex_dir)
    os.makedirs(dex_dir)
    print("\n3/6 转成 dex（含 kotlin-stdlib 和 usb-serial）")
    run([
        t["java"], "-cp", t["d8_jar"], "com.android.tools.r8.D8",
        "--release",
        "--lib", t["android_jar"],
        "--min-api", MIN_SDK,
        "--output", dex_dir,
        classes_jar, t["usb_jar"], t["stdlib_jar"],
    ], "d8")

    dex = os.path.join(dex_dir, "classes.dex")
    if not os.path.exists(dex):
        sys.exit("d8 没产出 classes.dex")

    # ---------------- 4. 打包 ----------------
    print("\n4/6 把 dex 装进 apk")
    merged = os.path.join(BUILD_DIR, "merged.apk")
    with zipfile.ZipFile(base_apk) as zin, \
            zipfile.ZipFile(merged, "w", zipfile.ZIP_DEFLATED) as zout:
        for item in zin.infolist():
            if item.filename == "classes.dex":
                continue
            zout.writestr(item, zin.read(item.filename))
        zout.write(dex, "classes.dex")

    # ---------------- 5. zipalign ----------------
    aligned = os.path.join(BUILD_DIR, "aligned.apk")
    print("\n5/6 对齐")
    run([t["zipalign"], "-f", "4", merged, aligned], "zipalign")

    # ---------------- 6. 签名 ----------------
    ks = os.path.join(BUILD_DIR, "debug.keystore")
    if not os.path.exists(ks):
        print("\n    生成 debug 签名证书")
        run([
            t["keytool"], "-genkeypair",
            "-keystore", ks,
            "-alias", "androiddebugkey",
            "-storepass", "android",
            "-keypass", "android",
            "-keyalg", "RSA", "-keysize", "2048",
            "-validity", "10000",
            "-dname", "CN=Android Debug,O=Android,C=US",
        ], "keytool")

    print("\n6/6 签名")
    out = os.path.abspath(args.out)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    if os.path.exists(out):
        os.remove(out)
    run([
        t["java"], "-jar", t["apksigner_jar"], "sign",
        "--ks", ks,
        "--ks-pass", "pass:android",
        "--key-pass", "pass:android",
        "--v1-signing-enabled", "true",
        "--v2-signing-enabled", "true",
        "--out", out,
        aligned,
    ], "apksigner")

    v = run([
        t["java"], "-jar", t["apksigner_jar"], "verify", "--print-certs", out
    ], "apksigner verify", allow_fail=True)

    print("\n" + "=" * 60)
    print("APK: %s" % out)
    print("大小: %.2f MB" % (os.path.getsize(out) / 1048576.0))
    for line in (v.stdout or "").splitlines():
        if "Verified" in line or "Signer #1 certificate DN" in line:
            print("  " + line.strip())
    print("=" * 60)
    print("\n装到手机：")
    print('  adb install -r "%s"' % out)
    print("或者用 build 目录里的 apk 通过微信/局域网传过去手动安装。")


if __name__ == "__main__":
    main()
