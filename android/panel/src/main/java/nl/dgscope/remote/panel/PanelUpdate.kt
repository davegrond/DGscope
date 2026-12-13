package nl.dgscope.remote.panel

import android.content.Context
import android.os.Handler
import android.os.Looper
import org.json.JSONObject
import java.net.URL
import javax.net.ssl.HttpsURLConnection

/**
 * A newer release on GitHub: its version, its page, and the APK that the app
 * can fetch itself. The hash comes from the release, so the download can be
 * checked before the installer sees it.
 */
class AppUpdate(
    val current: String,
    val latest: String,
    val url: String,
    val apkUrl: String?,
    val sha256: String?,
    val bytes: Long,
)

/**
 * The app is installed by hand, so nothing else tells the user that a new
 * version exists. This asks GitHub for the newest release name and compares it
 * with the version in the package.
 */
object UpdateCheck {
    private const val API = "https://api.github.com/repos/davegrond/DGscope/releases/latest"

    fun installed(context: Context): String = try {
        context.packageManager.getPackageInfo(context.packageName, 0).versionName
            ?.trim()
            .orEmpty()
            .ifEmpty { "?" }
    } catch (e: Exception) {
        "?"
    }

    fun check(context: Context, onDone: (AppUpdate?) -> Unit) {
        val current = installed(context)
        // A version that the package does not give cannot be compared. Say
        // nothing about an update instead of offering one on a guess.
        if (current == "?") {
            Handler(Looper.getMainLooper()).post { onDone(null) }
            return
        }
        Thread {
            val found = try {
                fetch(current)
            } catch (e: Exception) {
                null
            }
            Handler(Looper.getMainLooper()).post { onDone(found) }
        }.apply { isDaemon = true }.start()
    }

    private fun fetch(current: String): AppUpdate? {
        val connection = URL(API).openConnection() as HttpsURLConnection
        connection.connectTimeout = 6000
        connection.readTimeout = 6000
        connection.setRequestProperty("Accept", "application/vnd.github+json")
        connection.setRequestProperty("User-Agent", "DGscope-panel")
        val text = connection.inputStream.bufferedReader().use { it.readText() }
        val json = JSONObject(text)
        val tag = json.optString("tag_name")
        val url = json.optString("html_url")
        val latest = tag.substringBefore('-').trim()
        if (url.isEmpty() || latest.isEmpty() || number(latest) <= number(current)) return null
        val apk = apkAsset(json)
        return AppUpdate(current, latest, url, apk?.url, apk?.sha256, apk?.bytes ?: 0L)
    }

    private class ApkAsset(val url: String, val sha256: String?, val bytes: Long)

    /** The release carries the panel APK next to the Windows file. */
    private fun apkAsset(json: JSONObject): ApkAsset? {
        val assets = json.optJSONArray("assets") ?: return null
        for (i in 0 until assets.length()) {
            val asset = assets.optJSONObject(i) ?: continue
            if (!asset.optString("name").endsWith(".apk", ignoreCase = true)) continue
            val href = asset.optString("browser_download_url")
            if (href.isEmpty()) continue
            val digest = asset.optString("digest").removePrefix("sha256:")
            return ApkAsset(
                href,
                digest.takeIf { it.length == 64 },
                asset.optLong("size"),
            )
        }
        return null
    }

    /** 1.54 becomes 1054, so two versions compare as whole numbers. */
    private fun number(text: String): Long =
        text.split('.').take(3).fold(0L) { acc, part ->
            acc * 1000 + (part.takeWhile { it.isDigit() }.toLongOrNull() ?: 0L).coerceAtMost(999L)
        }
}
