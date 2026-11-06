package com.recyclebin.ota

import java.io.File
import java.io.FileInputStream
import java.io.FileOutputStream
import java.io.InputStream
import java.io.OutputStream

/**
 * 板载串口（/dev/ttySx）实现，给安卓一体机用。
 *
 * 有两种用法，区别很重要：
 *
 * 1) 借用模式（一体机推荐）
 *    宿主 App 本来就已经打开着串口跑业务（JSON 收发）。这种情况下**不要**再 open 一次，
 *    同一个 tty 被打开两次，数据会被两个读线程分抢，两边都会收到半截帧。
 *    正确做法是把宿主已有的 InputStream / OutputStream 交给本类，并在 onTakeOver 里
 *    暂停业务读线程、在 onRelease 里恢复：
 *
 *        val link = TtySerialLink.borrow(port.inputStream, port.outputStream, "/dev/ttyS3") { pauseBiz() }
 *        link.start()
 *        OtaClient(link).upgrade(...)
 *        link.close()      // onRelease 里 resumeBiz()
 *
 * 2) 独立模式（调试用）
 *    自己打开设备节点。需要 App 有访问该节点的权限（系统签名或 root），
 *    否则会抛 FileNotFoundException / Permission denied。
 *    波特率通过 `stty` 配置——Android 6 以后 toybox 自带 stty。
 */
class TtySerialLink private constructor(
    private val input: InputStream,
    private val output: OutputStream,
    private val path: String,
    private val owned: Boolean,
    private val onTakeOver: (() -> Unit)?,
    private val onRelease: (() -> Unit)?
) : SerialLink {

    override val name: String get() = "TTY:$path"

    private val buffer = RingBuffer()

    @Volatile
    private var running = false

    @Volatile
    private var closed = false

    private var reader: Thread? = null
    private val writeLock = Any()

    /** 开始接收。借用模式下会先回调 onTakeOver，让宿主暂停业务读取。 */
    fun start() {
        if (running) return
        onTakeOver?.invoke()
        running = true
        reader = Thread({
            val tmp = ByteArray(512)
            try {
                while (running) {
                    val n = input.read(tmp)
                    if (n < 0) break
                    if (n > 0) buffer.push(tmp, n)
                }
            } catch (_: Exception) {
                // 串口被关掉或设备拔掉，正常退出
            }
        }, "ota-tty-reader").apply {
            isDaemon = true
            start()
        }
    }

    override fun write(data: ByteArray): Boolean {
        if (closed) return false
        return try {
            synchronized(writeLock) {
                output.write(data)
                output.flush()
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
        running = false
        buffer.close()
        try {
            reader?.join(300)
        } catch (_: InterruptedException) {
            Thread.currentThread().interrupt()
        }
        if (owned) {
            try {
                input.close()
            } catch (_: Exception) {
            }
            try {
                output.close()
            } catch (_: Exception) {
            }
        }
        onRelease?.invoke()
    }

    companion object {

        /** 一体机上常见的串口节点，按优先级排列。串口 3 在多数柜体机型上是 485。 */
        val DEFAULT_PATHS = arrayOf(
            "/dev/ttyS3", "/dev/ttyS4", "/dev/ttyS1", "/dev/ttyS2", "/dev/ttyS0"
        )

        /** 找一个存在且可读的串口节点，找不到返回 null。 */
        fun findAvailable(paths: Array<String> = DEFAULT_PATHS): String? =
            paths.firstOrNull { File(it).let { f -> f.exists() && f.canRead() } }

        /**
         * 借用宿主 App 已经打开的串口流。
         * @param onTakeOver 暂停业务读取（可为 null）
         * @param onRelease  恢复业务读取（可为 null）
         */
        fun borrow(
            input: InputStream,
            output: OutputStream,
            path: String = "borrowed",
            onTakeOver: (() -> Unit)? = null,
            onRelease: (() -> Unit)? = null
        ): TtySerialLink = TtySerialLink(input, output, path, false, onTakeOver, onRelease)

        /**
         * 自己打开设备节点并配置波特率。失败会抛异常，由调用方提示用户。
         */
        fun openPath(path: String, baudRate: Int = 115200): TtySerialLink {
            val file = File(path)
            if (!file.exists()) throw IllegalStateException("$path 不存在，这台设备没有这个串口")
            if (!file.canRead()) throw IllegalStateException("$path 没有读权限，需要系统签名或 root")

            configureTty(path, baudRate)

            return TtySerialLink(
                FileInputStream(file),
                FileOutputStream(file),
                path,
                true,
                null,
                null
            )
        }

        /**
         * 用 stty 把 tty 配成 8N1 原始模式。
         * 失败不抛异常——有些机型 tty 已经被系统配好了，或者没有 stty 命令，
         * 这时仍然可以试，只是波特率可能不对。
         */
        private fun configureTty(path: String, baudRate: Int): Boolean = try {
            val cmd = arrayOf(
                "sh", "-c",
                "stty -F $path $baudRate raw -echo -echoe -echok -crtscts clocal 2>&1"
            )
            val process = Runtime.getRuntime().exec(cmd)
            process.waitFor() == 0
        } catch (_: Exception) {
            false
        }
    }
}
