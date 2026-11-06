package com.recyclebin.ota

/**
 * OTA 协议：帧的组装、解析和两种校验。
 *
 * 帧格式（小端）：
 *   AA 55 | CMD | SEQ | LEN_L LEN_H | PAYLOAD | CRC_L CRC_H
 * CRC16 是 CCITT-FALSE（多项式 0x1021，初值 0xFFFF），覆盖 CMD 到负载末尾。
 * 整包校验用标准 CRC32（与 java.util.zip.CRC32 一致）。
 */
object OtaProtocol {

    const val HEAD0 = 0xAA
    const val HEAD1 = 0x55

    const val CMD_PING = 0x01
    const val CMD_BEGIN = 0x02
    const val CMD_DATA = 0x03
    const val CMD_END = 0x04
    const val CMD_JUMP = 0x05

    const val ST_OK = 0x00
    const val ST_UNKNOWN = 0x01
    const val ST_PARAM = 0x02
    const val ST_FLASH = 0x03
    const val ST_CRC = 0x04
    const val ST_NOSTART = 0x05
    const val ST_OFFSET = 0x06

    /** 单帧最大数据量，与 Bootloader 的 BL_DATA_MAX 对应 */
    const val DATA_MAX = 124

    /** 应用区上限，51KB */
    const val APP_MAX = 0xCC00

    data class Frame(val cmd: Int, val seq: Int, val payload: ByteArray)

    fun statusText(code: Int): String = when (code) {
        ST_OK -> "成功"
        ST_UNKNOWN -> "未知命令"
        ST_PARAM -> "参数不合法"
        ST_FLASH -> "Flash 擦写失败"
        ST_CRC -> "CRC 校验不通过"
        ST_NOSTART -> "还没收到 BEGIN"
        ST_OFFSET -> "偏移不合法"
        else -> "状态码 $code"
    }

    /** CRC-16/CCITT-FALSE */
    fun crc16(data: ByteArray, offset: Int = 0, length: Int = data.size - offset): Int {
        var crc = 0xFFFF
        for (i in offset until offset + length) {
            crc = crc xor ((data[i].toInt() and 0xFF) shl 8)
            repeat(8) {
                crc = if (crc and 0x8000 != 0) ((crc shl 1) xor 0x1021) and 0xFFFF
                else (crc shl 1) and 0xFFFF
            }
        }
        return crc
    }

    fun buildFrame(cmd: Int, seq: Int, payload: ByteArray = ByteArray(0)): ByteArray {
        val len = payload.size
        val out = ByteArray(6 + len + 2)
        out[0] = HEAD0.toByte()
        out[1] = HEAD1.toByte()
        out[2] = cmd.toByte()
        out[3] = seq.toByte()
        out[4] = (len and 0xFF).toByte()
        out[5] = ((len shr 8) and 0xFF).toByte()
        System.arraycopy(payload, 0, out, 6, len)

        val crc = crc16(out, 2, 4 + len)
        out[6 + len] = (crc and 0xFF).toByte()
        out[7 + len] = ((crc shr 8) and 0xFF).toByte()
        return out
    }

    /** 小端 32 位 */
    fun le32(value: Long): ByteArray = byteArrayOf(
        (value and 0xFF).toByte(),
        ((value shr 8) and 0xFF).toByte(),
        ((value shr 16) and 0xFF).toByte(),
        ((value shr 24) and 0xFF).toByte()
    )

    fun readLe32(data: ByteArray, offset: Int): Long =
        (data[offset].toLong() and 0xFF) or
        ((data[offset + 1].toLong() and 0xFF) shl 8) or
        ((data[offset + 2].toLong() and 0xFF) shl 16) or
        ((data[offset + 3].toLong() and 0xFF) shl 24)
}
