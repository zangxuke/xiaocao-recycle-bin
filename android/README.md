# 安卓端 OTA 升级

一个 App，两种设备都能跑 —— 区别只在“串口从哪来”。

| 设备 | 串口来源 | 实现 |
|---|---|---|
| 安卓手机 | USB Host + OTG + USB 转 485/串口 | `UsbSerialLink` |
| 安卓一体机 | 板载 `/dev/ttyS3`（串口 3 一般是 485） | `TtySerialLink` |

协议和流程（`OtaProtocol` / `OtaClient`）两边完全共用，换设备不用改一行。

## 目录

```
src/code_ota/android/
├── AndroidManifest.xml      清单：minSdk 21 / targetSdk 28，不依赖 AndroidX
├── build_apk.py             不用 Gradle 的构建脚本
├── ota/
│   ├── SerialLink.kt        串口抽象 + 带超时的环形缓冲
│   ├── UsbSerialLink.kt     手机：USB 转串口（usb-serial-for-android，MIT）
│   ├── TtySerialLink.kt     一体机：板载 tty，支持“借用”宿主已有串口
│   ├── OtaProtocol.kt       帧格式与 CRC，与 Bootloader 一一对应
│   ├── OtaClient.kt         握手 → BEGIN → DATA → END → JUMP
│   └── OtaActivity.kt       界面：选固件、切换传输方式、进度与日志
└── build/                   构建产物（OtaUpdater-debug.apk）
```

## 编译

```bat
cd src\code_ota\android
python build_apk.py
```

产物：`build/OtaUpdater-debug.apk`（约 0.6 MB，debug 自签名，能直接装）。

不依赖 Gradle / Android Studio。脚本依次调用 `aapt2 link` → `kotlinc` → `jar` → `d8`
→ `zipalign` → `apksigner`，工具链默认在 `~/.workbuddy/cache/andtools`，
可用环境变量 `ANDTOOLS` 指向别处。

> 如果以后要正经维护，建一个 Gradle 工程把 `ota/` 当源码目录引进去即可，
> 六个文件都不依赖 AndroidX，`OtaActivity` 用的是原生 `Activity`。

## 手机上用

1. 装 APK（`adb install -r build/OtaUpdater-debug.apk`，或直接传文件安装）
2. 接 **OTG 转接头 + USB 转 485**，A→A、B→B、GND 共地
3. 打开 App，传输方式选 **USB 串口**
4. 「选择固件 .bin」选编译出来的 `RecycleBin.bin`
5. 勾上「先发 u900」（板子在跑应用时必须勾）
6. 点「开始升级」

## 一体机上集成（关键）

一体机的 App 本来就常驻打开着 `/dev/ttyS3` 跑业务。**绝对不能自己再 open 一次** ——
同一个 tty 被两个读线程抢，双方都会收到半截帧，业务和升级一起坏。

正确做法是**借用**宿主已有的流，并在升级期间暂停业务读取：

```kotlin
// port 是宿主 App 现有的串口对象，需要有 inputStream / outputStream
val link = TtySerialLink.borrow(
    input = port.inputStream,
    output = port.outputStream,
    path = "/dev/ttyS3",
    onTakeOver = { serialBizPause() },     // 暂停业务读取线程
    onRelease = { serialBizResume() }      // 升级结束恢复
)
link.start()

val client = OtaClient(link)
client.requestUpgradeMode()                 // 发 {"o":"u900"}，让板子复位进 Bootloader
client.upgrade(binBytes, 0x0102, listener)  // 阻塞，必须放工作线程

link.close()                                // 触发 onRelease
```

只需要拷贝三个文件进宿主工程：`OtaProtocol.kt`、`OtaClient.kt`、`TtySerialLink.kt`
（`SerialLink.kt` 是接口和缓冲，也要一起拷）。

如果宿主的串口对象不暴露流，而是那种 `SerialPort` + JNI 的写法，就看它有没有
`getInputStream()` / `getOutputStream()`——绝大多数现成实现都有。

### 什么时候用独立模式

`TtySerialLink.openPath("/dev/ttyS3")` 会自己打开节点并用 `stty` 配波特率。
只在两种情况下用：调试、或者宿主 App 平时并不占着串口。
它需要 App 有访问该节点的权限（系统签名或 root）。

## 已知限制

- **一体机专用的部分无法在手机上验证**：`/dev/ttyS3` 能不能打开、业务串口让位是否干净，
  这两件事只能在一体机上跑。手机能验证的是协议、分包、重传、进度、UI，约占 95%。
- **单区升级没有回滚**：新固件逻辑有问题只能再刷回旧版本。
- **`OtaActivity` 是个调试界面**，正式集成时应该只保留 `OtaClient` + 传输层，
  界面按一体机的交互自己做。
