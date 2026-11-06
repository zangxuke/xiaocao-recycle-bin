package com.recyclebin.ota

import java.util.concurrent.TimeUnit
import java.util.concurrent.locks.ReentrantLock

/**
 * 串口抽象层。
 *
 * OTA 的协议和流程（OtaProtocol / OtaClient）只认这个接口，不关心底下是
 * USB 转串口、板载 tty，还是以后换成蓝牙透传。换传输方式只需要再写一个实现。
 *
 * 三个实现：
 *   UsbSerialLink  —— 手机通过 USB Host + CH340/CP210x 打开
 *   TtySerialLink  —— 一体机通过 /dev/ttyS3 打开，或借用宿主 App 已有的串口流
 */
interface SerialLink {

    /** 显示名，只用于日志，例如 "USB:/dev/bus/usb/001/002" */
    val name: String

    /** 写一段数据，失败返回 false。 */
    fun write(data: ByteArray): Boolean

    /** 读一个字节，超时返回 -1。 */
    fun readByte(timeoutMs: Int): Int

    /** 丢掉接收缓冲里的残留数据。 */
    fun flushInput()

    /** 关闭串口，释放读线程。可重复调用。 */
    fun close()
}

/**
 * 带超时的环形缓冲。
 *
 * 串口是异步到达的，而 OtaClient 是"发一帧等一帧"的同步模型，
 * 所以这里用一条后台读线程往缓冲里灌，主流程按需按超时取。
 * 缓冲满了丢最老的数据——OTA 帧本身有 CRC，丢了会被上层判定为坏帧并重发。
 */
internal class RingBuffer(private val capacity: Int = 8192) {

    private val lock = ReentrantLock()
    private val cond = lock.newCondition()
    private val buf = ByteArray(capacity)
    private var head = 0
    private var tail = 0
    @Volatile
    private var closed = false

    fun push(data: ByteArray, length: Int = data.size) {
        if (length <= 0) return
        lock.lock()
        try {
            for (i in 0 until length) {
                buf[tail] = data[i]
                tail = (tail + 1) % capacity
                if (tail == head) head = (head + 1) % capacity
            }
            cond.signalAll()
        } finally {
            lock.unlock()
        }
    }

    /** 取一个字节，超时返回 -1。 */
    fun read(timeoutMs: Int): Int {
        lock.lock()
        try {
            var remain = timeoutMs.toLong()
            while (head == tail) {
                if (remain <= 0 || closed) return -1
                val start = System.nanoTime()
                cond.await(remain, TimeUnit.MILLISECONDS)
                remain -= (System.nanoTime() - start) / 1_000_000L
            }
            val b = buf[head].toInt() and 0xFF
            head = (head + 1) % capacity
            return b
        } catch (e: InterruptedException) {
            Thread.currentThread().interrupt()
            return -1
        } finally {
            lock.unlock()
        }
    }

    fun clear() {
        lock.lock()
        try {
            head = 0
            tail = 0
        } finally {
            lock.unlock()
        }
    }

    /** 唤醒所有等待者，让读线程能退出。 */
    fun close() {
        lock.lock()
        try {
            closed = true
            cond.signalAll()
        } finally {
            lock.unlock()
        }
    }
}
