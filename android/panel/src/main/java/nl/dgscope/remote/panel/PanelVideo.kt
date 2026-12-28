package nl.dgscope.remote.panel

import nl.dgscope.remote.panelText
import android.graphics.BitmapFactory
import android.util.Base64
import androidx.activity.compose.BackHandler
import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.*
import androidx.compose.material3.Text
import androidx.compose.runtime.*
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.ImageBitmap
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.*
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.ScopeKey
import org.json.JSONObject
import java.net.HttpURLConnection
import java.net.URL

private data class Snapshot(val busy: Boolean, val status: String, val image: ImageBitmap?)

private suspend fun snapshot(host: String, capture: Boolean) = withContext(Dispatchers.IO) {
    val base = host.trim().trimEnd('/').let { if (it.startsWith("http")) it else "http://$it" }
    val connection = URL("$base/api/v1/video").openConnection() as HttpURLConnection
    try {
        connection.requestMethod = if (capture) "POST" else "GET"
        connection.setRequestProperty("X-DGscope-Video", "1")
        connection.connectTimeout = 4000
        connection.readTimeout = 9000
        connection.useCaches = false
        connection.instanceFollowRedirects = false
        val data = JSONObject(connection.inputStream.bufferedReader().use { it.readText() })
        val image = data.optString("png").takeIf { it.isNotEmpty() }?.let {
            val bytes = Base64.decode(it, Base64.DEFAULT)
            BitmapFactory.decodeByteArray(bytes, 0, bytes.size)?.asImageBitmap()
        }
        Snapshot(data.optBoolean("busy"), data.optString("status", "Open VIDEO on the desktop, then refresh."), image)
    } finally {
        connection.disconnect()
    }
}

@Composable
fun PanelVideo(host: String, close: () -> Unit) {
    BackHandler(onBack = close)
    var image by remember(host) { mutableStateOf<ImageBitmap?>(null) }
    var status by remember { mutableStateOf("") }
    var action by remember(host) { mutableIntStateOf(0) }
    var busy by remember { mutableStateOf(false) }
    LaunchedEffect(host, action) {
        if (host.isBlank()) {
            status = "Connect to DGscope and open VIDEO on the desktop."
            return@LaunchedEffect
        }
        busy = true
        image = null
        status = "Loading…"
        try {
            if (action > 0) snapshot(host, true)
            repeat(480) {
                val frame = snapshot(host, false)
                status = frame.status
                if (!frame.busy) {
                    image = frame.image
                    return@LaunchedEffect
                }
                delay(500)
            }
            status = "Capture still pending. Refresh to check."
        } catch (e: CancellationException) {
            throw e
        } catch (_: Exception) {
            status = "Video unavailable. Check the desktop connection."
        } finally {
            busy = false
        }
    }
    Column(Modifier.fillMaxSize().background(ScopeColors.Background).padding(10.dp)) {
        Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
            listOf("REFRESH", "CAPTURE", "CLOSE").forEachIndexed { index, text ->
                ScopeKey(text, {
                    if (index == 2) close()
                    else if (!busy) action = if (index == 1) maxOf(action, 0)+1 else minOf(action, 0)-1
                }, height = 38.dp, fontSize = 11.sp, modifier = Modifier.weight(1f))
            }
        }
        Text(panelText(status), color = ScopeColors.Text, fontSize = 12.sp, modifier = Modifier.padding(vertical = 8.dp))
        image?.let { Image(it, "Composite video", modifier = Modifier.fillMaxSize()) }
    }
}
