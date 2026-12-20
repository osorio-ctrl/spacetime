package org.spacetime

import android.app.Activity
import android.app.PendingIntent
import android.content.*
import android.content.pm.PackageInstaller
import android.content.pm.PackageManager
import android.net.Uri
import android.os.Build
import android.provider.Settings
import android.util.Log
import java.io.File
import java.net.URL
import java.util.concurrent.Executors
import java.util.concurrent.atomic.AtomicBoolean
import javax.net.ssl.HttpsURLConnection

internal object Updates {
    private const val base = "https://raw.githubusercontent.com/osorio-ctrl/spacetime/updates/"
    private val worker = Executors.newSingleThreadExecutor()
    private val busy = AtomicBoolean()
    @Volatile private var prompted = false
    @Volatile private var lastCheck = 0L

    private fun <T> fetch(name: String, read: (java.io.InputStream) -> T): T {
        val connection = URL(base + name).openConnection() as HttpsURLConnection
        try {
            connection.connectTimeout = 6500
            connection.readTimeout = 15000
            connection.instanceFollowRedirects = false
            connection.useCaches = false
            check(connection.responseCode == 200)
            return connection.inputStream.use(read)
        } finally { connection.disconnect() }
    }

    @Suppress("DEPRECATION")
    fun verify(context: Context, candidate: File, version: Long): Boolean {
        val pm = context.packageManager
        val flags = PackageManager.GET_SIGNING_CERTIFICATES
        val installed = pm.getPackageInfo(context.packageName, flags)
        val apk = pm.getPackageArchiveInfo(candidate.path, flags) ?: return false
        val original = installed.signingInfo?.apkContentsSigners?.singleOrNull() ?: return false
        return apk.packageName == installed.packageName && apk.longVersionCode == version &&
            version > installed.longVersionCode && apk.signingInfo?.apkContentsSigners?.singleOrNull() == original
    }

    fun checkNow(activity: Activity) {
        val now = System.currentTimeMillis()
        if (prompted && !activity.packageManager.canRequestPackageInstalls()) return
        if (now - lastCheck < 3600000L || !busy.compareAndSet(false, true)) return
        worker.execute {
            val apk = File(activity.cacheDir, "pending.apk")
            try {
                val index = fetch("version.txt") { source ->
                    val bytes = ByteArray(256)
                    var count = 0
                    while (count < bytes.size) {
                        val n = source.read(bytes,count,bytes.size-count)
                        if (n < 0) break
                        count += n
                    }
                    require(count < bytes.size)
                    String(bytes,0,count,Charsets.US_ASCII)
                }
                val update = UpdateChannel.parse(index, BuildConfig.VERSION_CODE.toLong())
                if (update != null) {
                    fetch("Spacetime.apk") { update.receive(it,apk) }
                    check(verify(activity, apk, update.version))
                    if (activity.isDestroyed || activity.isFinishing) return@execute
                    if (activity.packageManager.canRequestPackageInstalls()) install(activity,apk)
                    else {
                        activity.runOnUiThread {
                            if (activity.hasWindowFocus()) {
                                prompted = true
                                val uri = Uri.parse("package:" + activity.packageName)
                                runCatching { activity.startActivity(Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES, uri)) }
                            }
                        }
                        return@execute
                    }
                }
                lastCheck = System.currentTimeMillis()
            } catch (e: Exception) {
                Log.i("Spacetime", "Canal de actualización no disponible", e)
            } finally {
                apk.delete()
                busy.set(false)
            }
        }
    }

    private fun install(context: Context, apk: File) {
        val installer = context.packageManager.packageInstaller
        val params = PackageInstaller.SessionParams(PackageInstaller.SessionParams.MODE_FULL_INSTALL)
        params.setAppPackageName(context.packageName)
        val id = installer.createSession(params)
        try {
            installer.openSession(id).use { session ->
                session.openWrite("base.apk",0,apk.length()).use { stream ->
                    apk.inputStream().use { it.copyTo(stream) }
                    session.fsync(stream)
                }
                val flags = PendingIntent.FLAG_UPDATE_CURRENT or
                    if (Build.VERSION.SDK_INT >= 31) PendingIntent.FLAG_MUTABLE else 0
                val result = PendingIntent.getBroadcast(context,id,Intent(context,InstallResult::class.java),flags)
                session.commit(result.intentSender)
            }
        } catch (e: Exception) {
            installer.abandonSession(id)
            throw e
        }
    }
}

class InstallResult : BroadcastReceiver() {
    @Suppress("DEPRECATION")
    override fun onReceive(context: Context, intent: Intent) {
        val status = intent.getIntExtra(PackageInstaller.EXTRA_STATUS, PackageInstaller.STATUS_FAILURE)
        if (status == PackageInstaller.STATUS_PENDING_USER_ACTION) {
            val approval = intent.getParcelableExtra<Intent>(Intent.EXTRA_INTENT) ?: return
            context.startActivity(approval.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK))
        } else Log.i("Spacetime", "Install status $status")
    }
}
