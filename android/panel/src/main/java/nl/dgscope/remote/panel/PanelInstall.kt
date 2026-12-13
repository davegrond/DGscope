package nl.dgscope.remote.panel

import android.app.Activity
import android.content.Intent
import android.net.Uri
import android.os.Handler
import android.os.Looper
import android.provider.Settings
import androidx.core.content.FileProvider
import java.io.File
import java.net.URL
import java.security.MessageDigest
import javax.net.ssl.HttpsURLConnection

/** What a download leaves behind: a file, a missing permission, or a fault. */
sealed class InstallResult {
    class Ready(val file: File) : InstallResult()
    object NeedsPermission : InstallResult()
    object BadHash : InstallResult()
    object Failed : InstallResult()
}

/**
 * Downloads the APK of a newer release and hands it to the system installer.
 * Android asks the user once to allow installs from this app; after that the
 * file goes straight to the confirmation screen. The release hash is checked
 * before the installer sees the file.
 */
object AppInstall {
    private const val NAME = "dgscope-panel.apk"
    private val main = Handler(Looper.getMainLooper())

    fun allowed(activity: Activity): Boolean =
        activity.packageManager.canRequestPackageInstalls()

    /** Opens the one system switch that lets this app start the installer. */
    fun askPermission(activity: Activity) {
        runCatching {
            activity.startActivity(
                Intent(
                    Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES,
                    Uri.parse("package:" + activity.packageName),
                ),
            )
        }
    }

    fun download(
        activity: Activity,
        update: AppUpdate,
        onProgress: (Int) -> Unit,
        onDone: (InstallResult) -> Unit,
    ) {
        val url = update.apkUrl
        if (!allowed(activity)) {
            onDone(InstallResult.NeedsPermission)
            return
        }
        if (url == null) {
            onDone(InstallResult.Failed)
            return
        }
        Thread {
            val dir = File(activity.cacheDir, "updates")
            dir.mkdirs()
            // A half file from an earlier try must not look like the new APK.
            dir.listFiles()?.forEach { it.delete() }
            val file = File(dir, NAME)
            val result = try {
                fetch(url, update, file, onProgress)
            } catch (e: Exception) {
                file.delete()
                InstallResult.Failed
            }
            main.post { onDone(result) }
        }.apply { isDaemon = true }.start()
    }

    private fun fetch(
        url: String,
        update: AppUpdate,
        file: File,
        onProgress: (Int) -> Unit,
    ): InstallResult {
        val connection = URL(url).openConnection() as HttpsURLConnection
        connection.connectTimeout = 8000
        connection.readTimeout = 20000
        connection.setRequestProperty("Accept", "application/octet-stream")
        connection.setRequestProperty("User-Agent", "DGscope-panel")
        val total = if (update.bytes > 0) update.bytes else connection.contentLengthLong
        val digest = MessageDigest.getInstance("SHA-256")
        var read = 0L
        var shown = -1
        connection.inputStream.use { input ->
            file.outputStream().use { output ->
                val buffer = ByteArray(64 * 1024)
                while (true) {
                    val count = input.read(buffer)
                    if (count < 0) break
                    output.write(buffer, 0, count)
                    digest.update(buffer, 0, count)
                    read += count
                    if (total > 0) {
                        val percent = (read * 100 / total).toInt().coerceIn(0, 100)
                        if (percent != shown) {
                            shown = percent
                            main.post { onProgress(percent) }
                        }
                    }
                }
            }
        }
        if (read == 0L) {
            file.delete()
            return InstallResult.Failed
        }
        val want = update.sha256
        if (want != null && !want.equals(hex(digest.digest()), ignoreCase = true)) {
            file.delete()
            return InstallResult.BadHash
        }
        return InstallResult.Ready(file)
    }

    /** The file is in the app cache, so the installer gets it through the provider. */
    fun install(activity: Activity, file: File) {
        val uri = FileProvider.getUriForFile(activity, activity.packageName + ".files", file)
        val intent = Intent(Intent.ACTION_VIEW).apply {
            setDataAndType(uri, "application/vnd.android.package-archive")
            addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)
        }
        runCatching { activity.startActivity(intent) }
    }

    private fun hex(bytes: ByteArray): String {
        val text = StringBuilder(bytes.size * 2)
        for (byte in bytes) text.append("%02x".format(byte))
        return text.toString()
    }
}
