package org.spacetime

import java.io.File
import java.io.InputStream
import java.security.MessageDigest

internal data class UpdateChannel(val version: Long, val size: Long, val digest: String) {
    companion object {
        fun parse(text: String, installed: Long): UpdateChannel? {
            val parts = text.trim().split(' ')
            if (parts.size != 4 || !parts[3].matches(Regex("[0-9a-f]{40}"))) return null
            val version = parts[0].toLongOrNull() ?: return null
            val size = parts[1].toLongOrNull() ?: return null
            if (version <= installed || version > 2100000000 || size !in 1..134217728L) return null
            if (!parts[2].matches(Regex("[0-9a-f]{64}"))) return null
            return UpdateChannel(version, size, parts[2])
        }
    }

    fun receive(source: InputStream, apk: File) {
        val hash = MessageDigest.getInstance("SHA-256")
        var count = 0L
        apk.outputStream().use { output ->
            val buf = ByteArray(65536)
            while (true) {
                val n = source.read(buf)
                if (n < 0) break
                count += n
                require(count <= size)
                hash.update(buf, 0, n)
                output.write(buf, 0, n)
            }
        }
        require(count == size && hash.digest().joinToString("") { "%02x".format(it) } == digest)
    }
}
