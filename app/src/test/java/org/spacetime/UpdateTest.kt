package org.spacetime

import org.junit.Assert.*
import org.junit.Test
import java.io.File
import java.security.MessageDigest

class UpdateTest {
    @Test fun acceptCompleteArtifactOnly() {
        val file = File.createTempFile("update-test",".apk")
        try {
            val candidate = System.getenv("ST_TEST_APK")?.let { File(it).readBytes() }
                ?: ByteArray(257321) { (it * 3).toByte() }
            val sha = MessageDigest.getInstance("SHA-256").digest(candidate).joinToString("") { "%02x".format(it) }
            val index = "2 ${candidate.size} $sha ${"a".repeat(40)}\n"
            val update = requireNotNull(UpdateChannel.parse(index,1))
            update.receive(candidate.inputStream(), file)
            assertArrayEquals(file.readBytes(),candidate)
            assertNull(UpdateChannel.parse(index,2))
            assertNull(UpdateChannel.parse(index,3))
            assertNull(UpdateChannel.parse(index.replace(sha,"invalid"),1))
            assertNull(UpdateChannel.parse(index.replace(candidate.size.toString(),"134217729"),1))
            assertNull(UpdateChannel.parse("<html>error</html>",1))
            assertTrue(runCatching { update.receive(candidate.inputStream(0,52),file) }.isFailure)
            assertTrue(runCatching { update.receive((candidate + 0.toByte()).inputStream(),file) }.isFailure)
            candidate[7] = (candidate[7].toInt() xor 1).toByte()
            assertTrue(runCatching { update.receive(candidate.inputStream(),file) }.isFailure)
        } finally { file.delete() }
    }
}
