package nl.dgscope.remote.panel

import android.content.Context
import android.os.Handler
import android.os.Looper
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.ScopeKey
import org.json.JSONObject
import java.net.URL
import javax.net.ssl.HttpsURLConnection

/** A newer release on GitHub, with the page that holds its files. */
class AppUpdate(val current: String, val latest: String, val url: String)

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
        return AppUpdate(current, latest, url)
    }

    /** 1.54 becomes 1054, so two versions compare as whole numbers. */
    private fun number(text: String): Long =
        text.split('.').take(3).fold(0L) { acc, part ->
            acc * 1000 + (part.takeWhile { it.isDigit() }.toLongOrNull() ?: 0L).coerceAtMost(999L)
        }
}

/** The version card: what runs here, what is new, and the page to fetch it. */
@Composable
fun PanelUpdate(
    current: String,
    update: AppUpdate?,
    checking: Boolean,
    onCheck: () -> Unit,
    onOpen: () -> Unit,
    onClose: () -> Unit,
) {
    Box(
        Modifier.fillMaxSize().background(Color(0xCC000000)),
        contentAlignment = Alignment.Center,
    ) {
        Column(
            Modifier
                .width(520.dp)
                .clip(RoundedCornerShape(8.dp))
                .background(ScopeColors.Panel)
                .border(1.dp, ScopeColors.PanelEdge, RoundedCornerShape(8.dp))
                .padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(10.dp),
        ) {
            Text("VERSIE", color = ScopeColors.Text, fontSize = 16.sp, fontWeight = FontWeight.Bold)
            Text(
                "Deze app: $current",
                color = ScopeColors.Text,
                fontSize = 13.sp,
                fontFamily = FontFamily.Monospace,
            )
            Text(
                when {
                    checking -> "Bezig met zoeken…"
                    update != null -> "Nieuw: ${update.latest}"
                    else -> "Nieuwste versie"
                },
                color = if (!checking && update != null) ScopeColors.Channel1 else ScopeColors.TextDim,
                fontSize = 13.sp,
                fontWeight = FontWeight.Bold,
                fontFamily = FontFamily.Monospace,
            )
            if (update != null) {
                ScopeKey(
                    "OPEN DOWNLOAD",
                    onClick = onOpen,
                    active = true,
                    activeColor = ScopeColors.Accent,
                    activeText = ScopeColors.ActiveText,
                    activeEdge = ScopeColors.Accent,
                    height = 40.dp,
                    modifier = Modifier.fillMaxWidth(),
                )
            }
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                ScopeKey(
                    "OPNIEUW",
                    onClick = onCheck,
                    enabled = !checking,
                    height = 40.dp,
                    modifier = Modifier.weight(1f),
                )
                ScopeKey(
                    "SLUIT",
                    onClick = onClose,
                    height = 40.dp,
                    modifier = Modifier.width(108.dp),
                )
            }
        }
    }
}
