package com.recyclebin.ota

import java.util.Locale
import java.util.zip.CRC32

/**
 * OTA 客户端：握手 -> 下发固件 -> 校验 -> 跳转。
 *
 * 只管协议，不管串口怎么来的。手机传 UsbSerialLink，一体机传 TtySerialLink，
 * 换成蓝牙透传时再写一个 SerialLink 实现即可，本类一行不用改。
 *
 * 用法（必须在工作线程里调用，别放主线程）：
 *   val client = OtaClient(link)
 *   client.requestUpgradeMode()        // 板子还在跑应用时，先让它复位进 Bootloader
 *   client.upgrade(binBytes, 0x0101, listener)
 */
class OtaClient(private val link: SerialLink) {

    interface Listener {
        fun onLog(message: String)
        fun onProgress(done: Int, total: Int)
    }

    data class PingInfo(val bootVersion: Int, val maxData: Int)

    private var seq = 0

    /**
     * 让正在跑应用的板子进入升级模式。
     *
     * 应用收到 {"o":"u900"} 会先回应答，100ms 后软复位；Bootloader 因为升级标志已置位，
     * 会停留等主机（BL_OTA_IDLE_MS = 180 秒），所以后面握手窗口很宽，不用抢那 500ms。
     *
     * 板子已经在 Bootloader 里时也可以调，只是没有任何应答，不影响后续升级。
     * 这里用阻塞 sleep，必须放在工作线程。
     */
    fun requestUpgradeMode(
        command: String = "{\"o\":\"u900\"}",
        settleMs: Long = 2500,
        listener: Listener? = null
    ): Boolean {
        listener?.onLog("发送 $command，让板子进入升级模式……")
        link.flushInput()
        if (!link.write(command.toByteArray(Charsets.UTF_8))) {
            listener?.onLog("发送失败：串口写不出去")
            return false
        }
        // 先收一下应用的应答，纯做日志，收不到也不影响
        val deadline = System.currentTimeMillis() + 600
        val sb = StringBuilder()
        while (System.currentTimeMillis() < deadline && sb.length < 120) {
            val b = readByteBefore(deadline) ?: break
            if (b == '\n'.code || b == '\r'.code) {
                if (sb.isNotEmpty()) break else continue
            }
            sb.append(b.toChar())
        }
        if (sb.isNotEmpty()) listener?.onLog("  应用应答：${sb.toString().trim()}")
        else listener?.onLog("  没收到应答（可能已经在 Bootloader 里，或串口不对）")

        Thread.sleep(settleMs)
        link.flushInput()
        listener?.onLog("  已等待 ${settleMs}ms，板子应已复位")
        return true
    }

    /** 握手。返回 null 表示一直没应答（板子还在跑应用，或者串口不对）。 */
    fun ping(retries: Int = 20, listener: Listener? = null): PingInfo? {
        repeat(retries) {
            val resp = request(OtaProtocol.CMD_PING, ByteArray(0), 300)
            if (resp != null && resp.size >= 5 && resp[0].toInt() == OtaProtocol.ST_OK) {
                val ver = (resp[1].toInt() and 0xFF) or ((resp[2].toInt() and 0xFF) shl 8)
                val maxData = (resp[3].toInt() and 0xFF) or ((resp[4].toInt() and 0xFF) shl 8)
                listener?.onLog(
                    String.format(Locale.US, "握手成功：Bootloader V%d.%02d，单帧 %d 字节",
                        ver shr 8, ver and 0xFF, maxData)
                )
                return PingInfo(ver, maxData)
            }
        }
        return null
    }

    /**
     * 完整升级流程。返回 true 表示新固件已被接受并开始运行。
     * 任意一步失败都会返回 false，板子停在 Bootloader 里等待重试，不会变砖。
     */
    fun upgrade(image: ByteArray, version: Int, listener: Listener): Boolean {
        if (image.isEmpty() || image.size > OtaProtocol.APP_MAX) {
            listener.onLog("固件大小不合法：${image.size} 字节")
            return false
        }

        val crc = CRC32().apply { update(image) }.value
        listener.onLog(
            String.format(Locale.US, "固件 %d 字节，CRC32=0x%08X", image.size, crc)
        )

        if (ping(30, listener) == null) {
            listener.onLog("握手失败：确认板子已进入升级模式（先发 u900 或重新上电）")
            return false
        }

        // BEGIN：板子收到后立即作废旧镜像，后续断电也不会跳到半截固件
        val begin = OtaProtocol.le32(image.size.toLong()) +
                OtaProtocol.le32(crc) +
                OtaProtocol.le32(version.toLong())
        val beginResp = request(OtaProtocol.CMD_BEGIN, begin, 2000)
        if (beginResp == null || beginResp.isEmpty() || beginResp[0].toInt() != OtaProtocol.ST_OK) {
            listener.onLog("BEGIN 失败：" + statusOf(beginResp))
            return false
        }

        // 末尾补齐到 4 字节，Bootloader 按半字写 Flash
        val padded = if (image.size % 4 == 0) image else
            image + ByteArray(4 - image.size % 4) { 0xFF.toByte() }

        var offset = 0
        val started = System.currentTimeMillis()

        while (offset < image.size) {
            val chunkLen = minOf(OtaProtocol.DATA_MAX, padded.size - offset)
            val payload = ByteArray(4 + chunkLen)
            System.arraycopy(OtaProtocol.le32(offset.toLong()), 0, payload, 0, 4)
            System.arraycopy(padded, offset, payload, 4, chunkLen)

            var ok = false
            var lastStatus = -1
            for (attempt in 1..5) {
                val resp = request(OtaProtocol.CMD_DATA, payload, 1500)
                if (resp != null && resp.size >= 5 && resp[0].toInt() == OtaProtocol.ST_OK) {
                    offset = OtaProtocol.readLe32(resp, 1).toInt()
                    ok = true
                    break
                }
                lastStatus = resp?.firstOrNull()?.toInt() ?: -1
            }

            if (!ok) {
                listener.onLog(
                    "偏移 0x%04X 连续 5 次失败：%s".format(
                        Locale.US, offset, if (lastStatus < 0) "无应答" else OtaProtocol.statusText(lastStatus)
                    )
                )
                return false
            }

            listener.onProgress(minOf(offset, image.size), image.size)
            val speed = offset / 1024.0 / ((System.currentTimeMillis() - started).coerceAtLeast(1) / 1000.0)
            if (offset % (OtaProtocol.DATA_MAX * 8) == 0) {
                listener.onLog(
                    String.format(Locale.US, "  已传 %d/%d 字节，%.1f KB/s",
                        offset, image.size, speed)
                )
            }
        }

        // END：板子自己算整包 CRC 比对，通过后写元数据
        val endPayload = OtaProtocol.le32(image.size.toLong()) + OtaProtocol.le32(crc)
        val endResp = request(OtaProtocol.CMD_END, endPayload, 8000)
        if (endResp == null || endResp.isEmpty() || endResp[0].toInt() != OtaProtocol.ST_OK) {
            listener.onLog("END 校验失败：" + statusOf(endResp))
            return false
        }
        listener.onLog("校验通过，元数据已写入")

        // JUMP：板子收到 END 后 200ms 也会自动跳，这条只是让流程更干脆
        request(OtaProtocol.CMD_JUMP, ByteArray(0), 500)
        listener.onLog("升级完成，板子开始运行新固件")
        return true
    }

    private fun statusOf(resp: ByteArray?): String =
        if (resp == null || resp.isEmpty()) "无应答" else OtaProtocol.statusText(resp[0].toInt())

    private fun request(cmd: Int, payload: ByteArray, timeoutMs: Int): ByteArray? {
        seq = (seq + 1) and 0xFF
        val current = seq

        link.flushInput()
        if (!link.write(OtaProtocol.buildFrame(cmd, current, payload))) return null

        val frame = readFrame(timeoutMs) ?: return null
        if (frame.cmd != (cmd or 0x80) || frame.seq != current) return null
        return frame.payload
    }

    private fun readFrame(timeoutMs: Int): OtaProtocol.Frame? {
        val deadline = System.currentTimeMillis() + timeoutMs

        // 找 AA 55
        var prev = -1
        while (true) {
            val b = readByteBefore(deadline) ?: return null
            if (prev == OtaProtocol.HEAD0 && b == OtaProtocol.HEAD1) break
            prev = b
        }

        val head = ByteArray(4)
        for (i in 0 until 4) head[i] = (readByteBefore(deadline) ?: return null).toByte()

        val cmd = head[0].toInt() and 0xFF
        val frameSeq = head[1].toInt() and 0xFF
        val len = (head[2].toInt() and 0xFF) or ((head[3].toInt() and 0xFF) shl 8)
        if (len > 256) return null

        val body = ByteArray(4 + len)
        System.arraycopy(head, 0, body, 0, 4)
        for (i in 0 until len) body[4 + i] = (readByteBefore(deadline) ?: return null).toByte()

        val crcLo = readByteBefore(deadline) ?: return null
        val crcHi = readByteBefore(deadline) ?: return null
        if (OtaProtocol.crc16(body) != (crcLo or (crcHi shl 8))) return null

        return OtaProtocol.Frame(cmd, frameSeq, body.copyOfRange(4, 4 + len))
    }

    private fun readByteBefore(deadline: Long): Int? {
        val remain = (deadline - System.currentTimeMillis()).toInt()
        if (remain <= 0) return null
        val b = link.readByte(remain)
        return if (b < 0) null else b
    }
}
