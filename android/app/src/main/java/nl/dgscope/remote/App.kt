package nl.dgscope.remote

import android.content.Context
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.drawWithContent
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.delay

/** What the screens show. The client writes it on the main thread. */
class RemoteState {
    var status by mutableStateOf("los")
    var connected by mutableStateOf(false)
    var settings by mutableStateOf<Settings?>(null)
    var frame by mutableStateOf<Frame?>(null)
    var measures by mutableStateOf<Map<Int, Map<String, Double>>>(emptyMap())
    var message by mutableStateOf<String?>(null)
    var notice by mutableStateOf<String?>(null) // short "done" line for a button
}

@Composable
fun RemoteApp(context: Context) {
    val prefs = remember {
        context.getSharedPreferences("dgscope", Context.MODE_PRIVATE)
    }
    var host by remember { mutableStateOf(prefs.getString("host", "").orEmpty()) }
    var code by remember { mutableStateOf("") }
    var showConnect by remember { mutableStateOf(host.isEmpty()) }
    var selectedChannel by remember { mutableStateOf(1) }
    val state = remember { RemoteState() }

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
        onDispose { client.stop() }
    }

    LaunchedEffect(Unit) {
        if (host.isNotEmpty()) {
            client.start(host, "", prefs.getString("token", "").orEmpty())
        }
    }

    LaunchedEffect(state.message) {
        if (state.message != null) {
            delay(4000)
            state.message = null
        }
    }

    LaunchedEffect(state.notice) {
        if (state.notice != null) {
            delay(4000)
            state.notice = null
        }
    }

    // One white line around the whole screen, like the case of the meter. It is
    // drawn after the content, because the top bar and the panels reach the
    // edges and would cover a border that the layout draws first.
    Box(Modifier.fillMaxSize().background(ScopeColors.Background).drawWithContent {
        drawContent()
        val line = 1.dp.toPx()
        drawRect(
            color = Color.White,
            topLeft = Offset(line / 2f, line / 2f),
            size = Size(size.width - line, size.height - line),
            style = Stroke(line),
        )
    }) {
        Column(Modifier.fillMaxSize()) {
            TopBar(
                state = state,
                client = client,
                onSettings = { showConnect = true },
            )
            Row(Modifier.fillMaxWidth().weight(1f)) {
                ScopeScreen(
                    state = state,
                    client = client,
                    selectedChannel = selectedChannel,
                    modifier = Modifier.weight(1f).fillMaxHeight(),
                )
                ControlsPanel(
                    state = state,
                    client = client,
                    selected = selectedChannel,
                    onSelect = { selectedChannel = it },
                    modifier = Modifier
                        .width(268.dp)
                        .fillMaxHeight()
                        .background(ScopeColors.Panel)
                        .padding(6.dp),
                )
            }
            StatusStrip(state)
        }

        if (showConnect) {
            ConnectPanel(
                host = host,
                onHostChange = { host = it },
                code = code,
                onCodeChange = { code = it },
                onConnect = {
                    prefs.edit().putString("host", host).apply()
                    showConnect = false
                    client.start(host, code, prefs.getString("token", "").orEmpty())
                },
                onClose = { if (host.isNotEmpty()) showConnect = false },
            )
        }

        // An error from the PC wins over the "done" line of a button.
        (state.message ?: state.notice)?.let { text ->
            Text(
                text,
                color = ScopeColors.Text,
                fontSize = 12.sp,
                modifier = Modifier
                    .align(Alignment.TopCenter)
                    .padding(top = 8.dp)
                    .clip(RoundedCornerShape(6.dp))
                    .background(if (state.message != null) ScopeColors.Warning else ScopeColors.Run)
                    .padding(horizontal = 12.dp, vertical = 6.dp),
            )
        }
    }
}

@Composable
private fun TopBar(state: RemoteState, client: RemoteClient, onSettings: () -> Unit) {
    val settings = state.settings
    val frame = state.frame
    val running = settings?.running == true
    var enkelTaps by remember { mutableStateOf(0) }
    var autoTaps by remember { mutableStateOf(0) }
    var middenTaps by remember { mutableStateOf(0) }
    val enkelFlash = litAfterTap(enkelTaps)
    val autoFlash = litAfterTap(autoTaps)
    val middenFlash = litAfterTap(middenTaps)
    Row(
        Modifier
            .fillMaxWidth()
            .height(30.dp)
            .background(ScopeColors.Panel)
            .padding(horizontal = 6.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(10.dp),
    ) {
        Text(
            (if (state.connected) "● " else "○ ") + state.status,
            color = if (state.connected) ScopeColors.Run else ScopeColors.TextDim,
            fontSize = 11.sp,
            fontWeight = FontWeight.Medium,
        )
        HeaderValue(formatSampleRate(frame?.sampleRate ?: 0.0))
        HeaderValue(formatPoints(frame?.points ?: 0))
        HeaderValue(formatTime(settings?.timebase))
        HeaderValue(settings?.let { formatSweep(it.trigger.sweep) + " CH" + it.trigger.source } ?: "–")
        Box(Modifier.weight(1f))
        Text(
            if (running) "LOOPT" else "GESTOPT",
            color = if (running) ScopeColors.Run else ScopeColors.TextDim,
            fontSize = 10.sp,
            fontWeight = FontWeight.Bold,
        )
        ModeButton(
            if (running) "STOP" else "START",
            active = running,
            activeColor = if (running) ScopeColors.Warning else ScopeColors.Run,
        ) { client.command(if (running) "stop" else "run") }
        // Each mode button answers the tap at once: it lights up and leaves
        // a line in the banner. ENKEL stays lit while the meter holds single
        // sweep, AUTO while Auto Setup runs.
        ModeButton(
            "ENKEL",
            active = enkelFlash || settings?.trigger?.sweep == "single",
        ) {
            enkelTaps++
            if (!state.connected) {
                state.notice = "Geen verbinding met de PC."
            } else {
                client.command("single")
                state.notice = "Eenmalige opname gestart: wacht op de trigger."
            }
        }
        ModeButton(
            "AUTO",
            active = autoFlash || settings?.autoscaling == true,
        ) {
            autoTaps++
            if (!state.connected) {
                state.notice = "Geen verbinding met de PC."
            } else {
                client.command("autoscale")
                state.notice = "Auto schalen gestart. Dit kan even duren."
            }
        }
        ModeButton("MIDDEN", active = middenFlash) {
            middenTaps++
            if (!state.connected) {
                state.notice = "Geen verbinding met de PC."
            } else if (!running) {
                state.notice = "MIDDEN werkt alleen als de meting loopt."
            } else {
                client.command("center")
                state.notice = "Triggerpunt naar het midden."
            }
        }
        SmallButton("Verbinden", onSettings)
    }
}

/** True for a moment after a tap, so a one-shot button shows it heard you. */
@Composable
private fun litAfterTap(taps: Int): Boolean {
    var lit by remember { mutableStateOf(false) }
    LaunchedEffect(taps) {
        if (taps > 0) {
            lit = true
            delay(1200)
            lit = false
        }
    }
    return lit
}

@Composable
private fun HeaderValue(text: String) {
    Text(
        text,
        color = ScopeColors.Text,
        fontSize = 11.sp,
        fontFamily = FontFamily.Monospace,
    )
}

@Composable
private fun ModeButton(
    text: String,
    active: Boolean = false,
    activeColor: Color = ScopeColors.Active,
    onClick: () -> Unit,
) {
    Text(
        text,
        color = if (active) ScopeColors.ActiveText else ScopeColors.Text,
        fontSize = 10.sp,
        fontWeight = FontWeight.Bold,
        modifier = Modifier
            .clip(RoundedCornerShape(4.dp))
            .background(if (active) activeColor else ScopeColors.Button)
            .border(1.dp, ScopeColors.ButtonEdge, RoundedCornerShape(4.dp))
            .clickable(onClick = onClick)
            .padding(horizontal = 8.dp, vertical = 4.dp),
    )
}

@Composable
private fun StatusStrip(state: RemoteState) {
    val settings = state.settings
    Row(
        Modifier
            .fillMaxWidth()
            .height(26.dp)
            .background(ScopeColors.Panel)
            .padding(horizontal = 6.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(6.dp),
    ) {
        for (channel in 1..2) {
            val current = settings?.channels?.firstOrNull { it.channel == channel }
            StatusChip(
                "CH$channel " + formatValue(current?.vdiv, "V/div") + " " +
                    formatValue(current?.offset, "V"),
                if (channel == 1) ScopeColors.Channel1 else ScopeColors.Channel2,
            )
        }
        settings?.trigger?.let { trigger ->
            StatusChip(
                "TRIG CH${trigger.source} " + formatValue(trigger.level, "V"),
                ScopeColors.TextDim,
            )
        }
        Box(Modifier.weight(1f))
        if (!state.connected) {
            StatusChip("geen verbinding", ScopeColors.Warning)
        }
    }
}

@Composable
private fun StatusChip(text: String, color: Color) {
    Text(
        text,
        color = color,
        fontSize = 10.sp,
        fontFamily = FontFamily.Monospace,
        modifier = Modifier
            .clip(RoundedCornerShape(3.dp))
            .background(ScopeColors.Background)
            .border(1.dp, ScopeColors.PanelEdge, RoundedCornerShape(3.dp))
            .padding(horizontal = 6.dp, vertical = 2.dp),
    )
}

@Composable
fun SmallButton(text: String, onClick: () -> Unit, modifier: Modifier = Modifier) {
    Text(
        text,
        color = ScopeColors.Text,
        fontSize = 11.sp,
        modifier = modifier
            .clip(RoundedCornerShape(4.dp))
            .background(ScopeColors.Button)
            .border(1.dp, ScopeColors.ButtonEdge, RoundedCornerShape(4.dp))
            .clickable(onClick = onClick)
            .padding(horizontal = 10.dp, vertical = 4.dp),
    )
}
