package com.recyclebin.ota

import android.hardware.usb.UsbManager
import com.hoho.android.usbserial.driver.UsbSerialPort
import com.hoho.android.usbserial.util.SerialInputOutputManager

/**
 * 基于 usb-serial-for-android（MIT）的 USB 转串口实现，给安卓手机用。
 *
 * 手机没有 /dev/ttySx 这种板载串口，普通 App 也打不开 /dev/ttyUSB0，
 * 必须走 USB Host：申请设备权限 -> 拿到文件描述符 -> 交给 CH340/CP210x 驱动读写。
 *
 * 常见芯片都在库的默认探测表里：CH340/CH341、CP2102/CP2109、FT232、PL2303、CDC-ACM。
 */
class UsbSerialLink(private val port: UsbSerialPort) : SerialLink {

    override val name: String get() = "USB:" + (port.device.deviceName ?: "unknown")

    private val buffer = RingBuffer()

    @Volatile
    private var closed = false

    private var ioManager: SerialInputOutputManager? = null
    private val writeLock = Any()

    /**
     * 打开串口并启动接收线程。
     * 调用前必须先拿到 USB 权限，否则 openDevice 会返回 null。
     */
    fun start(manager: UsbManager, baudRate: Int = 115200) {
        val connection = manager.openDevice(port.device)
            ?: throw IllegalStateException("打不开 USB 设备，可能还没授权（拔插一次再授权）")

        port.open(connection)
        port.setParameters(baudRate, 8, UsbSerialPort.STOPBITS_1, UsbSerialPort.PARITY_NONE)
        port.dtr = true
        port.rts = true

        ioManager = SerialInputOutputManager(port, object : SerialInputOutputManager.Listener {
            override fun onNewData(data: ByteArray) = buffer.push(data)
            override fun onRunError(e: Exception) = Unit
        }).also { it.start() }
    }

    override fun write(data: ByteArray): Boolean {
        if (closed) return false
        return try {
            synchronized(writeLock) {
                port.write(data, 2000)
            }
            true
        } catch (_: Exception) {
            false
        }
    }

    override fun readByte(timeoutMs: Int): Int = buffer.read(timeoutMs)

    override fun flushInput() = buffer.clear()

    override fun close() {
        if (closed) return
        closed = true
        buffer.close()
        try {
            ioManager?.stop()
        } catch (_: Exception) {
        }
        try {
            port.close()
        } catch (_: Exception) {
        }
    }
}
