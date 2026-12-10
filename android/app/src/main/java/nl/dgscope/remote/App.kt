package nl.dgscope.remote

import android.app.Activity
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
import androidx.compose.foundation.layout.offset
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
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.activity.compose.BackHandler
import androidx.compose.runtime.rememberCoroutineScope
import kotlinx.coroutines.launch
import kotlinx.coroutines.delay

@Composable
fun RemoteApp(context: Context) {
    val prefs = remember {
        context.getSharedPreferences("dgscope", Context.MODE_PRIVATE)
    }
    var host by remember { mutableStateOf(prefs.getString("host", "").orEmpty()) }
    var showConnect by remember { mutableStateOf(host.isEmpty()) }
    var showScan by remember { mutableStateOf(false) }
    var selectedChannel by remember { mutableStateOf(1) }
    val activity = LocalContext.current as? Activity
    val state = remember { RemoteState() }
    val scope = rememberCoroutineScope()
    val crt = rememberCrtPower()
    var notesOn by remember { mutableStateOf(false) }

    val client = remember {
        RemoteClient(object : RemoteClient.Listener {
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
                state.message = if (ok) null else (message ?: "Command refused.")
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
            client.start(host)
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

    val quit: () -> Unit = {
        scope.launch {
            client.stop()
            crt.powerOff()
            activity?.finish()
        }
    }

    BackHandler { if (!notesOn) quit() else notesOn = false }

    CrtScreen(crt) {
    // One dark grey line around the whole screen, like the case of the meter.
    // It is drawn after the content, because the top bar and the panels reach
    // the edges and would cover a border that the layout draws first.
    Box(Modifier.fillMaxSize().background(ScopeColors.Background).drawWithContent {
        drawContent()
        val line = 1.dp.toPx()
        drawRect(
            color = ScopeColors.Frame,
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
                onQuit = quit,
                notes = notesOn,
                onNotes = {
                    if (!notesOn) {
                        client.command("stop")
                        state.notice = "Scope gestopt voor de notitie."
                    }
                    notesOn = !notesOn
                },
            )
            Row(Modifier.fillMaxWidth().weight(1f)) {
                ScopeScreen(
                    state = state,
                    client = client,
                    selectedChannel = selectedChannel,
                    notesOn = notesOn,
                    onNotesDone = { notesOn = false },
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
                onScan = { showScan = true },
                onConnect = {
                    prefs.edit().putString("host", host).apply()
                    showConnect = false
                    client.start(host)
                },
                onClose = { if (host.isNotEmpty()) showConnect = false },
            )
        }

        // The scanner sits over the connect dialog. A good code fills the
        // address, saves it and connects at once, so there is nothing to type.
        if (showScan) {
            ScanPanel(
                onCode = { scanned ->
                    host = scanned
                    prefs.edit().putString("host", scanned).apply()
                    showScan = false
                    showConnect = false
                    client.start(scanned)
                },
                onClose = { showScan = false },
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
}

@Composable
private fun TopBar(
    state: RemoteState,
    client: RemoteClient,
    onSettings: () -> Unit,
    onQuit: () -> Unit,
    notes: Boolean,
    onNotes: () -> Unit,
) {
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
            .height(42.dp)
            .background(ScopeColors.Panel)
            .padding(horizontal = 6.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(7.dp),
    ) {
        Text(
            (if (state.connected) "● " else "○ ") + state.status,
            color = if (state.connected) ScopeColors.Run else ScopeColors.TextDim,
            fontSize = 10.sp,
            fontWeight = FontWeight.Medium,
            maxLines = 1,
        )
        HeaderValue(formatSampleRate(frame?.sampleRate ?: 0.0))
        HeaderValue(formatPoints(frame?.points ?: 0))
        HeaderValue(formatTime(settings?.timebase))
        HeaderValue(settings?.let { formatSweep(it.trigger.sweep) + " CH" + it.trigger.source } ?: "–")
        Box(Modifier.weight(1f))
        // The run key carries the state: STOP while the meter runs, START when
        // it is still. Its LED shows the same thing at a glance.
        ScopeKey(
            if (running) "STOP" else "START",
            onClick = { client.command(if (running) "stop" else "run") },
            active = running,
            activeColor = if (running) ScopeColors.Warning else ScopeColors.Run,
            activeText = ScopeColors.ActiveText,
            activeEdge = if (running) ScopeColors.Warning else ScopeColors.Run,
            height = 32.dp,
            modifier = Modifier.width(72.dp),
        )
        // Each mode key answers the tap at once: it lights up and leaves a
        // line in the banner. ENKEL stays lit while the meter holds single
        // sweep, AUTO while Auto Setup runs.
        ScopeKey(
            "SINGLE",
            onClick = {
                enkelTaps++
                if (!state.connected) {
                    state.notice = "No link to the PC."
                } else {
                    client.command("single")
                    state.notice = "Single capture started: waiting for the trigger."
                }
            },
            active = enkelFlash || settings?.trigger?.sweep == "single",
            led = true,
            height = 32.dp,
            modifier = Modifier.width(70.dp),
        )
        ScopeKey(
            "AUTO",
            onClick = {
                autoTaps++
                if (!state.connected) {
                    state.notice = "No link to the PC."
                } else {
                    client.command("autoscale")
                    state.notice = "Autoscale started. This can take a while."
                }
            },
            active = autoFlash || settings?.autoscaling == true,
            led = true,
            height = 32.dp,
            modifier = Modifier.width(62.dp),
        )
        ScopeKey(
            "CENTER",
            onClick = {
                middenTaps++
                if (!state.connected) {
                    state.notice = "No link to the PC."
                } else if (!running) {
                    state.notice = "CENTER works only while the meter is running."
                } else {
                    client.command("center")
                    state.notice = "Trigger point moved to the center."
                }
            },
            active = middenFlash,
            led = true,
            height = 32.dp,
            modifier = Modifier.width(78.dp),
        )
        // The chalk: stops the meter and opens the notes on the plot.
        ScopeKey(
            "✎",
            onClick = onNotes,
            active = notes,
            activeColor = ScopeColors.Accent,
            activeText = ScopeColors.ActiveText,
            activeEdge = ScopeColors.Accent,
            height = 32.dp,
            fontSize = 15.sp,
            modifier = Modifier.width(34.dp),
        )
        ScopeKey(
            "Connect",
            onClick = onSettings,
            height = 32.dp,
            modifier = Modifier.width(86.dp),
        )
        // Closing the phone app is this key: Android has no close button of
        // its own, and a swipe away often leaves the link open.
        ScopeKey(
            "✕",
            onClick = onQuit,
            height = 32.dp,
            fontSize = 13.sp,
            textColor = ScopeColors.Warning,
            modifier = Modifier.width(34.dp),
        )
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
        fontSize = 10.sp,
        fontFamily = FontFamily.Monospace,
        maxLines = 1,
    )
}

@Composable
private fun StatusStrip(state: RemoteState) {
    val settings = state.settings
    Row(
        Modifier
            .fillMaxWidth()
            .height(28.dp)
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
                vertical = 1.dp,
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
            StatusChip(
                "no link",
                ScopeColors.Warning,
                vertical = 1.dp,
                modifier = Modifier.offset(y = (-1).dp),
            )
        }
    }
}

@Composable
private fun StatusChip(
    text: String,
    color: Color,
    vertical: Dp = 2.dp,
    modifier: Modifier = Modifier,
) {
    Text(
        text,
        color = color,
        fontSize = 10.sp,
        fontFamily = FontFamily.Monospace,
        modifier = modifier
            .clip(RoundedCornerShape(4.dp))
            .background(ScopeColors.Background)
            .border(1.dp, ScopeColors.PanelEdge, RoundedCornerShape(4.dp))
            .padding(horizontal = 6.dp, vertical = vertical),
    )
}
