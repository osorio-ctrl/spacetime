package org.spacetime

import org.junit.Assert.*
import org.junit.Assume.assumeTrue
import org.junit.Test
import java.io.File
import java.net.URL
import javax.net.ssl.HttpsURLConnection

/** Optional integration test. Never installs the artifact or sends credentials. */
class ChannelDownloadTest {
    @Test fun downloadPublishedUpgrade() {
        val folder = System.getenv("ST_CHANNEL_DIR")
        assumeTrue(folder != null)
        val output = File(requireNotNull(folder))
        check(output.isDirectory)
        val base = "https://raw.githubusercontent.com/osorio-ctrl/spacetime/updates/"
        fun connection(name: String) = (URL(base+name).openConnection() as HttpsURLConnection).apply {
            connectTimeout = 6500
            readTimeout = 15000
            instanceFollowRedirects = false
            useCaches = false
            assertEquals(200,responseCode)
        }
        val index = connection("version.txt").inputStream.bufferedReader(Charsets.US_ASCII).use { it.readLine() }
        val update = requireNotNull(UpdateChannel.parse(index,1L))
        assertNull(UpdateChannel.parse(index,update.version))
        val target = File(output,"Spacetime.apk")
        connection("Spacetime.apk").inputStream.use { update.receive(it,target) }
        assertEquals(update.size,target.length())
        println("Verified remote version ${update.version}, ${update.size} bytes, ${update.digest}")
    }
}
