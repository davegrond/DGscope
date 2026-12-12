package nl.dgscope.remote.panel

import android.app.Activity
import android.content.Context
import android.content.Intent
import android.net.Uri
import android.os.SystemClock
import androidx.activity.compose.BackHandler
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.aspectRatio
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.toArgb
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.lifecycle.Lifecycle
import androidx.lifecycle.LifecycleEventObserver
import androidx.lifecycle.LifecycleOwner
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import nl.dgscope.remote.ChalkBoard
import nl.dgscope.remote.ConnectPanel
import nl.dgscope.remote.CrtScreen
import nl.dgscope.remote.FrameRate
import nl.dgscope.remote.MeterMode
import nl.dgscope.remote.RemoteClient
import nl.dgscope.remote.RemoteState
import nl.dgscope.remote.ScanPanel
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.ScopeCommands
import nl.dgscope.remote.ScopeKey
import nl.dgscope.remote.TimeLadder
import nl.dgscope.remote.VdivLadder
import nl.dgscope.remote.formatValue
import nl.dgscope.remote.ladderStep
import nl.dgscope.remote.rememberCrtPower
import org.json.JSONObject

/**
 * The panel app: the same client and functions as the wide app, laid out as
 * the front of the meter. Portrait, a screen on top, four knobs and twelve
 * keys under it, and the readouts at the bottom.
 */
@Composable
fun PanelApp() {
    val context = LocalContext.current
    val prefs = remember { context.getSharedPreferences("dgscope", Context.MODE_PRIVATE) }
    var host by remember { mutableStateOf(prefs.getString("host", "").orEmpty()) }
    var showConnect by remember { mutableStateOf(host.isEmpty()) }
    var showScan by remember { mutableStateOf(false) }
    var selectedChannel by remember { mutableStateOf(1) }
    var notesOn by remember { mutableStateOf(false) }
    var markersOn by remember { mutableStateOf(false) }
    var markers by remember { mutableStateOf<MarkerPlace?>(null) }
    var plotView by remember { mutableStateOf(PlotView.Time) }
    var mathKind by remember { mutableStateOf(MathKind.Sum) }
    var fftDb by remember { mutableStateOf(true) }
    var testOn by remember { mutableStateOf(false) }
    var localMode by remember { mutableStateOf<MeterMode?>(null) }
    var persistOn by remember { mutableStateOf(false) }
    var averageCount by remember { mutableStateOf(1) }
    var backOn by remember { mutableStateOf(false) }
    var backIndex by remember { mutableStateOf(0) }
    var update by remember { mutableStateOf<AppUpdate?>(null) }
    var checkingVersion by remember { mutableStateOf(true) }
    var showSettings by remember { mutableStateOf(false) }
    val state = remember { RemoteState() }
    val rate = remember { FrameRate() }
    val history = remember { FrameHistory() }
    val averageTrace = remember(selectedChannel, averageCount) { SweepAverage() }
    val meter = remember { VirtualMeter() }
    val activity = LocalContext.current as? Activity
    val scope = rememberCoroutineScope()
    val crt = rememberCrtPower()

    val client = remember {
        RemoteClient(object : RemoteClient.Listener {
            override fun onWelcome(settings: nl.dgscope.remote.Settings) {
                state.settings = settings
            }

            override fun onFrame(frame: nl.dgscope.remote.Frame) {
                state.frame = frame
                history.push(frame)
                rate.add(frame.seq, SystemClock.elapsedRealtime())
            }

            override fun onSettings(settings: nl.dgscope.remote.Settings) {
                state.settings = settings
            }

            override fun onInstrument(instrument: nl.dgscope.remote.Instrument) {
                state.instrument = instrument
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

    val commands: ScopeCommands = if (testOn) meter else client

    // The knobs and a tap on the screen use the same steps, so both feel the
    // same and the ladders stay in one place. A step reads the value of this
    // moment, not of the drawing that made the key, so a quick second tap
    // starts where the first one ended.
    val liveCommands = rememberUpdatedState(commands)
    val stepVdiv: (Int) -> Unit = { amount ->
        val vdiv = state.settings?.channels?.firstOrNull { it.channel == selectedChannel }?.vdiv
        liveCommands.value.command(
            "channel.set",
            JSONObject().put("channel", selectedChannel)
                .put("vdiv", ladderStep(vdiv ?: 0.5, amount, VdivLadder)),
        )
    }
    val stepTime: (Int) -> Unit = { amount ->
        val timebase = state.settings?.timebase
        if (state.settings?.running == true && timebase != null)
            liveCommands.value.command("timebase.set", JSONObject().put("s_div", ladderStep(timebase, amount, TimeLadder)))
        else
            state.message = "Press START to change the time/div."
    }
    // A hold and drag on the screen sends one position for the chosen channel
    // when the finger lifts; the plot already shows the trace under the finger.
    val stepOffset: (Double) -> Unit = { want ->
        liveCommands.value.command(
            "channel.set",
            JSONObject().put("channel", selectedChannel).put("offset", want),
        )
    }

    DisposableEffect(Unit) { onDispose { client.stop() } }

    LaunchedEffect(Unit) { if (host.isNotEmpty()) client.start(host) }

    // The stream belongs to the screen: a phone that lies down must not pull
    // frames or keep a socket open. The readout clears at once, and the link
    // comes back when the app shows again.
    val lifecycle = (activity as? LifecycleOwner)?.lifecycle
    val testNow = rememberUpdatedState(testOn)
    val hostNow = rememberUpdatedState(host)
    val leftApp = remember { mutableStateOf(false) }
    DisposableEffect(lifecycle) {
        val observer = LifecycleEventObserver { _, event ->
            when (event) {
                Lifecycle.Event.ON_STOP -> {
                    leftApp.value = true
                    client.stop()
                    rate.clear()
                }
                Lifecycle.Event.ON_START -> if (leftApp.value) {
                    leftApp.value = false
                    if (!testNow.value && hostNow.value.isNotEmpty())
                        client.start(hostNow.value)
                }
                else -> Unit
            }
        }
        lifecycle?.addObserver(observer)
        onDispose { lifecycle?.removeObserver(observer) }
    }
    val inBackground = leftApp.value

    // A link that stopped sending must not keep its last good numbers on
    // screen: the readout falls back to a dash after a short silence.
    LaunchedEffect(inBackground) {
        if (inBackground) return@LaunchedEffect
        while (true) {
            delay(1000)
            rate.tick(SystemClock.elapsedRealtime())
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

    // The history stands still while the plot rolls back, so the frame that the
    // finger found does not slide away under it.
    LaunchedEffect(backOn) { history.hold = backOn }

    // One check at launch: GitHub holds the newest release name. A phone that is
    // offline gets no line and no error.
    LaunchedEffect(Unit) {
        UpdateCheck.check(context) { found ->
            update = found
            checkingVersion = false
        }
    }

    val span = (state.settings?.timebase ?: 0.0) * 10.0
    val triggerLevel = state.settings?.trigger?.level ?: 0.0
    val rising = state.settings?.trigger?.slope != "falling"
    val markerMeasures = state.measures[selectedChannel]
    val markerPeriod = markerMeasures?.get("period")
        ?: markerMeasures?.get("frequency")?.takeIf { it > 0.0 }?.let { 1.0 / it }
        ?: 0.0

    // Auto place follows the chosen channel: a new channel or timebase puts the
    // markers back on one period of the trace that the knobs work on.
    LaunchedEffect(markersOn, selectedChannel, state.settings?.timebase) {
        if (!markersOn) {
            markers = null
            return@LaunchedEffect
        }
        markers = autoPlaceMarkers(state.frame, selectedChannel, triggerLevel, rising, markerPeriod, span)
            ?: MarkerPlace(0.25f, 0.75f)
    }

    // TEST runs a meter made by the app itself: a block on CH1 and a sine on
    // CH2. The same knobs and keys drive it, so the panel works without a link.
    LaunchedEffect(testOn) {
        if (testOn) {
            client.stop()
            state.frame = null
            rate.clear()
            state.settings = meter.settings
            state.measures = meter.measures
            state.instrument = meter.instrument
        } else {
            rate.clear()
            if (host.isNotEmpty()) client.start(host)
        }
    }

    LaunchedEffect(testOn, inBackground) {
        if (!testOn || inBackground) return@LaunchedEffect
        while (true) {
            state.settings = meter.settings
            val frame = meter.frame()
            state.frame = frame
            history.push(frame)
            rate.add(frame.seq, SystemClock.elapsedRealtime())
            state.measures = meter.measures
            state.instrument = meter.instrument
            delay(100)
        }
    }

    // Roll-back: the plot shows a frame from the history, with the time between
    // that frame and the newest one.
    val newest = history.newest()
    val backView = if (backOn) history.at(backIndex)?.let { frame ->
        // The origin of the frame moves with the signal. A meter that keeps it
        // still falls back to the span of the frames between, so the age is
        // never a zero that says nothing.
        val byOrigin = (newest?.t0 ?: frame.t0) - frame.t0
        val perFrame = if (frame.points > 1) frame.dt * (frame.points - 1) else 0.0
        val steps = ((newest?.seq ?: frame.seq) - frame.seq).coerceAtLeast(0L)
        BackView(frame, if (byOrigin > 0.0) byOrigin else steps * perFrame)
    } else null
    val stepBack: (Int) -> Unit = { steps ->
        val size = history.size
        if (size > 0) backIndex = (backIndex + steps).coerceIn(0, size - 1)
    }

    // Middelen: every new frame feeds an exponential average of the chosen
    // channel. A new channel or a new count starts a fresh line.
    val averageLine = remember(state.frame?.seq, averageCount, selectedChannel, plotView) {
        if (averageCount <= 1 || plotView != PlotView.Time) null
        else averageTrace.add(
            state.frame?.channels?.firstOrNull { it.channel == selectedChannel },
            averageCount,
        )
    }

    val place = markers
    val markerTime = place?.let { if (span > 0.0) (it.b - it.a) * span else null }
    val deltaByChannel: Map<Int, Double?> = if (place == null) emptyMap() else mapOf(
        1 to markerDelta(state.frame, 1, place),
        2 to markerDelta(state.frame, 2, place),
    )

    val markerText = when {
        place != null -> "ΔT " + formatValue(markerTime, "s") +
            " · " + formatValue(markerTime?.takeIf { it != 0.0 }?.let { 1.0 / kotlin.math.abs(it) }, "Hz") +
            " · ΔV CH1 " + formatValue(deltaByChannel[1], "V") +
            " · CH2 " + formatValue(deltaByChannel[2], "V")
        markersOn -> "A and B on the screen"
        else -> "markers off"
    }
    val statusText = buildList {
        add(
            state.message ?: state.notice
                ?: if (testOn) "TEST · $markerText" else markerText
        )
        update?.let { add("version ${it.latest} available") }
    }.joinToString(" · ")

    // The meter picks scope, multimeter or generator. The phone follows it and
    // shows the screen that belongs to the mode; only a live scope has knobs.
    // The DMM key also switches the meter; the local pick holds the screen
    // while the link restarts, and the meter takes over once it confirms.
    val instrumentMode = state.instrument?.mode ?: MeterMode.Scope
    val mode = localMode ?: instrumentMode
    LaunchedEffect(instrumentMode) {
        if (localMode == instrumentMode) localMode = null
    }
    val selectMode: (MeterMode) -> Unit = { target ->
        localMode = target
        val name = when (target) {
            MeterMode.Dmm -> "dmm"
            MeterMode.Gen -> "gen"
            MeterMode.Scope -> "scope"
        }
        commands.command("mode.set", JSONObject().put("mode", name))
    }

    val quit: () -> Unit = {
        scope.launch {
            client.stop()
            crt.powerOff()
            activity?.finish()
        }
    }

    BackHandler {
        when {
            showSettings -> showSettings = false
            notesOn -> notesOn = false
            backOn -> backOn = false
            else -> quit()
        }
    }

    fun openNotes() {
        if (!notesOn) {
            // A moving trace under the chalk is useless: stop the meter first.
            commands.command("stop")
            state.notice = "Scope stopped for the note."
        }
        notesOn = !notesOn
    }

    CrtScreen(crt, Modifier.fillMaxSize()) {
        Column(Modifier.fillMaxSize().background(ScopeColors.Background).padding(bottom = 10.dp)) {
            PanelHeader(
                state, testOn, mode, notesOn, mode == MeterMode.Scope,
                { openNotes() }, quit,
            )
            when (mode) {
                MeterMode.Dmm -> PanelDmm(
                    state.instrument, commands,
                    state.message ?: state.notice,
                    { selectMode(MeterMode.Scope) },
                    Modifier.weight(1f),
                )
                MeterMode.Gen -> PanelGen(
                    state.instrument, commands,
                    state.message ?: state.notice,
                    Modifier.weight(1f),
                )
                MeterMode.Scope -> {
                    Box(Modifier.fillMaxWidth().padding(horizontal = 8.dp)) {
                        PanelPlot(
                            state, selectedChannel, plotView, mathKind, fftDb, place, markerTime,
                            persistOn, averageLine, backView,
                            onMarkers = { markers = it },
                            onToggleFftScale = { fftDb = !fftDb },
                            onNextMath = { mathKind = MathKind.values()[(mathKind.ordinal + 1) % MathKind.values().size] },
                            onTimeStep = stepTime,
                            onVdivStep = stepVdiv,
                            onOffset = stepOffset,
                            onBackStep = stepBack,
                            onLive = { backOn = false },
                            modifier = Modifier.fillMaxWidth().aspectRatio(1.25f),
                        )
                        if (notesOn)
                            ChalkBoard(
                                onDone = { notesOn = false },
                                modifier = Modifier.fillMaxWidth().aspectRatio(1.25f),
                            )
                    }
                    PanelStrip(state, statusText, rate)
                    Column(Modifier.weight(1f).fillMaxWidth().padding(bottom = 4.dp)) {
                        PanelKnobs(state, commands, selectedChannel, stepVdiv, stepTime)
                        PanelKeys(
                            state, commands, selectedChannel, notesOn,
                            { selectedChannel = it }, { showSettings = true }, { openNotes() },
                            Modifier.padding(top = 6.dp),
                        )
                        PanelMarkers(
                            markersOn, testOn, plotView,
                            { markersOn = !markersOn },
                            {
                                markersOn = true
                                markers = autoPlaceMarkers(state.frame, selectedChannel, triggerLevel, rising, markerPeriod, span)
                                    ?: MarkerPlace(0.25f, 0.75f)
                            },
                            { plotView = if (plotView == PlotView.Spectrum) PlotView.Time else PlotView.Spectrum },
                            { plotView = if (plotView == PlotView.Math) PlotView.Time else PlotView.Math },
                            { selectMode(MeterMode.Dmm) },
                            { testOn = !testOn },
                        )
                        PanelTools(
                            persistOn, averageCount, backOn,
                            { persistOn = !persistOn },
                            { averageCount = if (averageCount >= 64) 1 else averageCount * 4 },
                            {
                                backOn = !backOn
                                backIndex = 0
                                plotView = PlotView.Time
                            },
                        )
                        PanelReadings(state, selectedChannel)
                        Spacer(Modifier.weight(1f))
                    }
                }
            }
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

        if (showSettings) {
            PanelSettings(
                host = host,
                version = remember { UpdateCheck.installed(context) },
                update = update,
                checking = checkingVersion,
                onTheme = { index ->
                    ScopeColors.select(index)
                    prefs.edit().putInt("theme", index).apply()
                },
                grid = ScopeColors.gridLevel,
                axis = ScopeColors.axisLevel,
                onGrid = { percent ->
                    ScopeColors.setGrid(percent)
                    prefs.edit().putInt("grid", ScopeColors.gridLevel).apply()
                },
                onAxis = { percent ->
                    ScopeColors.setAxis(percent)
                    prefs.edit().putInt("axis", ScopeColors.axisLevel).apply()
                },
                channel1 = ScopeColors.channel1Override,
                channel2 = ScopeColors.channel2Override,
                onChannelColor = { channel, color ->
                    if (channel == 1) ScopeColors.setChannel1(color) else ScopeColors.setChannel2(color)
                    val key = if (channel == 1) "channel1Color" else "channel2Color"
                    prefs.edit().putInt(key, color?.toArgb() ?: 0).apply()
                },
                onConnect = {
                    showSettings = false
                    showConnect = true
                },
                onScan = {
                    showSettings = false
                    showScan = true
                },
                onCheck = {
                    checkingVersion = true
                    UpdateCheck.check(context) { found ->
                        update = found
                        checkingVersion = false
                    }
                },
                onOpen = {
                    update?.let { found ->
                        runCatching {
                            context.startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(found.url)))
                        }
                    }
                },
                onClose = { showSettings = false },
            )
        }

    }
}
