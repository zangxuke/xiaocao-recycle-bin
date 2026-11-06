package com.recyclebin.ota

import android.app.Activity
import android.app.PendingIntent
import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.graphics.Color
import android.hardware.usb.UsbManager
import android.os.Build
import android.os.Bundle
import android.text.InputType
import android.widget.Button
import android.widget.CheckBox
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.ProgressBar
import android.widget.RadioButton
import android.widget.RadioGroup
import android.widget.ScrollView
import android.widget.TextView
import android.widget.Toast
import com.hoho.android.usbserial.driver.UsbSerialProber
import kotlin.concurrent.thread

/**
 * 板卡 OTA 升级界面。
 *
 * 同一份代码同时服务两种设备，靠传输方式切换：
 *   - 手机：USB Host + USB 转 485/串口（需要 OTG 线）
 *   - 安卓一体机：板载 /dev/ttyS3（串口 3 通常就是 485）
 *
 * 整个文件不依赖 AndroidX，只用系统 API，方便在没有 Gradle 的环境里直接编译。
 */
class OtaActivity : Activity() {

    private lateinit var logView: TextView
    private lateinit var scroll: ScrollView
    private lateinit var progress: ProgressBar
    private lateinit var startButton: Button
    private lateinit var usbRadio: RadioButton
    private lateinit var ttyRadio: RadioButton
    private lateinit var ttyPathView: EditText
    private lateinit var versionView: EditText
    private lateinit var enterOtaBox: CheckBox

    private var imageBytes: ByteArray? = null

    private val permissionReceiver = object : BroadcastReceiver() {
        override fun onReceive(context: Context, intent: Intent) {
            if (intent.action != ACTION_USB_PERMISSION) return
            if (intent.getBooleanExtra(UsbManager.EXTRA_PERMISSION_GRANTED, false)) {
                appendLog("USB 已授权，开始升级")
                startUpgrade()
            } else {
                appendLog("USB 授权被拒绝，无法升级")
                startButton.isEnabled = true
            }
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(buildUi())

        val filter = IntentFilter(ACTION_USB_PERMISSION)
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            registerReceiver(permissionReceiver, filter, Context.RECEIVER_NOT_EXPORTED)
        } else {
            @Suppress("UnspecifiedRegisterReceiverFlag")
            registerReceiver(permissionReceiver, filter)
        }

        detectTransport()
    }

    override fun onDestroy() {
        try {
            unregisterReceiver(permissionReceiver)
        } catch (_: Exception) {
        }
        super.onDestroy()
    }

    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        super.onActivityResult(requestCode, resultCode, data)
        if (requestCode != REQ_FILE || resultCode != RESULT_OK) return

        val uri = data?.data ?: return
        try {
            imageBytes = contentResolver.openInputStream(uri)?.use { it.readBytes() }
        } catch (e: Exception) {
            appendLog("读文件失败：${e.message}")
            return
        }
        val size = imageBytes?.size ?: 0
        if (size == 0) {
            appendLog("文件是空的，换一个再试")
            startButton.isEnabled = false
            return
        }
        if (size > OtaProtocol.APP_MAX) {
            appendLog("固件 $size 字节，超过应用区上限 ${OtaProtocol.APP_MAX}，不能烧")
            startButton.isEnabled = false
            return
        }
        appendLog("已选择：${uri.lastPathSegment}，$size 字节")
        startButton.isEnabled = true
    }

    // ---------------------------------------------------------------- 界面

    private fun buildUi(): LinearLayout {
        val root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(28, 40, 28, 24)
        }

        root.addView(TextView(this).apply {
            text = "板卡 OTA 升级"
            textSize = 20f
            setTextColor(Color.BLACK)
        })

        root.addView(TextView(this).apply {
            text = "手机：OTG 线 + USB 转 485/串口　一体机：板载 /dev/ttyS3"
            textSize = 11f
            setTextColor(Color.GRAY)
            setPadding(0, 6, 0, 12)
        })

        val group = RadioGroup(this)
        usbRadio = RadioButton(this).apply { text = "USB 串口（手机，需 OTG）"; id = 1 }
        ttyRadio = RadioButton(this).apply { text = "板载串口（一体机）"; id = 2 }
        group.addView(usbRadio)
        group.addView(ttyRadio)
        group.setOnCheckedChangeListener { _, _ -> refreshTransportEnabled() }
        root.addView(group)

        ttyPathView = EditText(this).apply {
            setText(TtySerialLink.findAvailable() ?: "/dev/ttyS3")
            textSize = 13f
            inputType = InputType.TYPE_CLASS_TEXT
        }
        root.addView(ttyPathView)

        val versionRow = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
        versionRow.addView(TextView(this).apply {
            text = "版本号 0x"
            textSize = 13f
            setTextColor(Color.DKGRAY)
            setPadding(0, 14, 8, 0)
        })
        versionView = EditText(this).apply {
            setText("0101")
            textSize = 13f
            inputType = InputType.TYPE_CLASS_TEXT
            width = 220
        }
        versionRow.addView(versionView)
        root.addView(versionRow)

        enterOtaBox = CheckBox(this).apply {
            text = "先发 u900 让板子复位进升级模式（板子在跑应用时勾上）"
            textSize = 12f
            isChecked = true
        }
        root.addView(enterOtaBox)

        val buttons = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
        buttons.addView(Button(this).apply {
            text = "选择固件 .bin"
            setOnClickListener { pickFile() }
        })
        startButton = Button(this).apply {
            text = "开始升级"
            isEnabled = false
            setOnClickListener { beginClick() }
        }
        buttons.addView(startButton)
        root.addView(buttons)

        val buttons2 = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
        buttons2.addView(Button(this).apply {
            text = "扫描 USB"
            setOnClickListener { dumpUsbDevices() }
        })
        buttons2.addView(Button(this).apply {
            text = "清空"
            setOnClickListener { logView.text = "" }
        })
        root.addView(buttons2)

        progress = ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal).apply {
            max = 100
        }
        root.addView(progress)

        logView = TextView(this).apply {
            textSize = 11f
            setTextColor(Color.DKGRAY)
            setTextIsSelectable(true)
            setPadding(0, 8, 0, 0)
        }
        scroll = ScrollView(this).apply { addView(logView) }
        root.addView(scroll, LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT, 0, 1f
        ))

        return root
    }

    private fun refreshTransportEnabled() {
        ttyPathView.isEnabled = ttyRadio.isChecked
        ttyPathView.alpha = if (ttyRadio.isChecked) 1f else 0.4f
    }

    /** 启动时自动选一个能用的传输方式，并把它打印出来。 */
    private fun detectTransport() {
        val manager = getSystemService(Context.USB_SERVICE) as UsbManager
        val usbCount = try {
            UsbSerialProber.getDefaultProber().findAllDrivers(manager).size
        } catch (_: Exception) {
            0
        }
        val tty = TtySerialLink.findAvailable()

        when {
            usbCount > 0 -> {
                usbRadio.isChecked = true
                appendLog("检测到 $usbCount 个 USB 串口设备")
            }
            tty != null -> {
                ttyRadio.isChecked = true
                ttyPathView.setText(tty)
                appendLog("检测到板载串口 $tty")
            }
            else -> {
                usbRadio.isChecked = true
                appendLog("没检测到串口设备，下面是手机看到的全部 USB 设备：")
                dumpUsbDevices()
            }
        }
        refreshTransportEnabled()
    }

    /**
     * 把手机看到的 USB 设备原样列出来。
     *
     * 排查时就靠这段日志分两种情况：
     *   - 一个设备都没有 → OTG 没生效（华为要先开 OTG 开关），或者线/供电不行
     *   - 有设备但驱动数是 0 → 芯片型号不在 usb-serial-for-android 的支持表里
     */
    private fun dumpUsbDevices() {
        val manager = getSystemService(Context.USB_SERVICE) as UsbManager
        val list = try {
            manager.deviceList
        } catch (e: Exception) {
            appendLog("读 USB 设备列表失败：${e.message}")
            return
        }

        appendLog("---- USB 设备 ${list.size} 个 ----")
        if (list.isEmpty()) {
            appendLog("一个都没有。手机侧按顺序查：")
            appendLog("1) 华为 EMUI 5.x：设置 → 更多 → OTG 连接，把开关打开")
            appendLog("2) 插上后状态栏应出现 USB 图标，10 分钟无操作会自动关闭")
            appendLog("3) 换一根确定能传数据的 OTG 线")
            appendLog("4) 拔插后等 3 秒再点一次「扫描 USB」")
            return
        }

        for (d in list.values) {
            appendLog(
                String.format(
                    "%s VID=%04X PID=%04X 类=%d/%d 接口=%d %s",
                    d.deviceName, d.vendorId, d.productId,
                    d.deviceClass, d.deviceSubclass, d.interfaceCount,
                    d.productName ?: ""
                )
            )
        }
        val drivers = UsbSerialProber.getDefaultProber().findAllDrivers(manager)
        appendLog("---- 串口驱动识别到 ${drivers.size} 个 ----")
        if (drivers.isEmpty()) {
            appendLog("设备在，但驱动不认识。把上面那行 VID/PID 发我，我加进探测表。")
        }
    }

    // ---------------------------------------------------------------- 流程

    private fun pickFile() {
        val intent = Intent(Intent.ACTION_GET_CONTENT).apply { type = "*/*" }
        startActivityForResult(intent, REQ_FILE)
    }

    private fun beginClick() {
        if (imageBytes == null) {
            Toast.makeText(this, "先选一个 .bin 固件", Toast.LENGTH_SHORT).show()
            return
        }
        if (usbRadio.isChecked) requestUsbPermission() else startUpgrade()
    }

    private fun requestUsbPermission() {
        val manager = getSystemService(Context.USB_SERVICE) as UsbManager
        val driver = UsbSerialProber.getDefaultProber().findAllDrivers(manager).firstOrNull()
        if (driver == null) {
            appendLog("没找到 USB 串口设备，先看这份清单：")
            dumpUsbDevices()
            return
        }
        if (manager.hasPermission(driver.device)) {
            startUpgrade()
            return
        }
        // FLAG_IMMUTABLE 只有 Android 12 起是强制的。低版本尤其 EMUI 5/6 上
        // 带上它偶发收不到授权广播，所以只在 S 及以上才加。
        val flags = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
            PendingIntent.FLAG_IMMUTABLE or PendingIntent.FLAG_UPDATE_CURRENT
        } else {
            PendingIntent.FLAG_UPDATE_CURRENT
        }
        val intent = PendingIntent.getBroadcast(this, 0, Intent(ACTION_USB_PERMISSION), flags)
        appendLog("请求 USB 权限，请在弹窗里点「允许」")
        manager.requestPermission(driver.device, intent)
    }

    private fun startUpgrade() {
        val bytes = imageBytes ?: return
        val version = parseVersion(versionView.text.toString())

        progress.progress = 0
        startButton.isEnabled = false

        thread(name = "ota-upgrade") {
            var link: SerialLink? = null
            try {
                link = openLink()
                appendLog("串口已打开：${link.name}")

                val client = OtaClient(link)
                if (enterOtaBox.isChecked) client.requestUpgradeMode(listener = uiListener())

                val ok = client.upgrade(bytes, version, uiListener())
                if (ok) progress.progress = 100

                runOnUiThread {
                    Toast.makeText(
                        this@OtaActivity,
                        if (ok) "升级成功" else "升级失败，看日志",
                        Toast.LENGTH_LONG
                    ).show()
                }
            } catch (e: Exception) {
                appendLog("异常：${e.message}")
            } finally {
                try {
                    link?.close()
                } catch (_: Exception) {
                }
                runOnUiThread { startButton.isEnabled = true }
            }
        }
    }

    private fun openLink(): SerialLink {
        if (usbRadio.isChecked) {
            val manager = getSystemService(Context.USB_SERVICE) as UsbManager
            val driver = UsbSerialProber.getDefaultProber().findAllDrivers(manager).firstOrNull()
                ?: throw IllegalStateException("USB 串口设备不见了，重新插一下")
            val port = driver.ports.firstOrNull()
                ?: throw IllegalStateException("这个 USB 设备没有可用串口")
            return UsbSerialLink(port).also { it.start(manager, BAUD_RATE) }
        }

        val path = ttyPathView.text.toString().trim()
        if (path.isEmpty()) throw IllegalStateException("串口路径是空的")
        val link = TtySerialLink.openPath(path, BAUD_RATE)
        link.start()
        return link
    }

    private fun uiListener(): OtaClient.Listener = object : OtaClient.Listener {
        override fun onLog(message: String) = appendLog(message)
        override fun onProgress(done: Int, total: Int) {
            runOnUiThread { progress.progress = done * 100 / total.coerceAtLeast(1) }
        }
    }

    private fun appendLog(message: String) {
        runOnUiThread {
            logView.append(message + "\n")
            scroll.post { scroll.fullScroll(ScrollView.FOCUS_DOWN) }
        }
    }

    /** "0101" 或 "0x0101" 都接受，非法时退回默认版本 */
    private fun parseVersion(text: String): Int = try {
        text.trim().removePrefix("0x").removePrefix("0X").toInt(16)
    } catch (_: Exception) {
        DEFAULT_VERSION
    }

    companion object {
        private const val ACTION_USB_PERMISSION = "com.recyclebin.ota.USB_PERMISSION"
        private const val BAUD_RATE = 115200
        private const val DEFAULT_VERSION = 0x0101
        private const val REQ_FILE = 1001
    }
}
