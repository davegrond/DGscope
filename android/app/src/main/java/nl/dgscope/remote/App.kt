package nl.dgscope.remote

import android.content.Context
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.systemBarsPadding
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Tab
import androidx.compose.material3.TabRow
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp

/** What the screens show. The client writes it on the main thread. */
class RemoteState {
    var status by mutableStateOf("los")
    var connected by mutableStateOf(false)
    var settings by mutableStateOf<Settings?>(null)
    var frame by mutableStateOf<Frame?>(null)
    var measures by mutableStateOf<Map<Int, Map<String, Double>>>(emptyMap())
    var message by mutableStateOf<String?>(null)
}

@Composable
fun RemoteApp(context: Context) {
    val prefs = remember { context.getSharedPreferences("dgscope", Context.MODE_PRIVATE) }
    val state = remember { RemoteState() }
    var host by remember { mutableStateOf(prefs.getString("host", "").orEmpty()) }
    var page by remember { mutableStateOf(0) }

    val client = remember {
        RemoteClient(object : RemoteClient.Listener {
            override fun onPaired(token: String) {
                prefs.edit().putString("token", token).apply()
            }

            override fun onWelcome(settings: Settings) {
                state.settings = settings
            }

            override fun onFrame(frame: Frame) {
                state.frame = frame
            }

            override fun onSettings(settings: Settings) {
                state.settings = settings
            }

            override fun onMeasurements(channel: Int, values: Map<String, Double>) {
                state.measures = state.measures.toMutableMap().apply { put(channel, values) }
            }

            override fun onAck(ok: Boolean, message: String?) {
                state.message = if (ok) null else (message ?: "Opdracht geweigerd.")
            }

            override fun onStatus(text: String, connected: Boolean) {
                state.status = text
                state.connected = connected
            }
        })
    }

    DisposableEffect(Unit) {
        onDispose { client.close() }
    }

    LaunchedEffect(Unit) {
        val savedHost = prefs.getString("host", "").orEmpty()
        val savedToken = prefs.getString("token", "").orEmpty()
        if (savedHost.isNotEmpty()) host = savedHost
        if (savedHost.isNotEmpty() && savedToken.isNotEmpty()) client.connect(savedHost, savedToken)
    }

    // Android 15 and later draw under the system bars; keep the header clear.
    Column(Modifier.fillMaxSize().systemBarsPadding().padding(12.dp)) {
        Row(
            Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceBetween,
        ) {
            Text(
                (if (state.connected) "● " else "○ ") + state.status,
                style = MaterialTheme.typography.labelLarge,
            )
            Text(
                state.settings?.let { formatTime(it.timebase) } ?: "–",
                style = MaterialTheme.typography.labelLarge,
            )
        }

        TabRow(selectedTabIndex = page, modifier = Modifier.padding(top = 8.dp)) {
            Tab(selected = page == 0, onClick = { page = 0 }, text = { Text("Scope") })
            Tab(selected = page == 1, onClick = { page = 1 }, text = { Text("Besturing") })
            Tab(selected = page == 2, onClick = { page = 2 }, text = { Text("Verbinden") })
        }

        state.message?.let {
            Text(
                it,
                color = MaterialTheme.colorScheme.error,
                style = MaterialTheme.typography.bodySmall,
                modifier = Modifier.padding(top = 4.dp),
            )
        }

        when (page) {
            0 -> ScopeScreen(state, Modifier.weight(1f))
            1 -> ControlsScreen(state, client, Modifier.weight(1f))
            else -> ConnectScreen(
                host = host,
                onHostChange = { host = it },
                onPair = { code ->
                    prefs.edit().putString("host", host).apply()
                    client.pair(host, code)
                },
                onConnect = {
                    prefs.edit().putString("host", host).apply()
                    client.connect(host, prefs.getString("token", "").orEmpty())
                },
                modifier = Modifier.weight(1f),
            )
        }
    }
}
