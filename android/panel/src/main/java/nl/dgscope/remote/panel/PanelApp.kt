package nl.dgscope.remote.panel

import android.app.Activity
import android.content.Context
import android.content.Intent
import android.net.Uri
import androidx.activity.compose.BackHandler
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.unit.dp
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import nl.dgscope.remote.ChalkBoard
import nl.dgscope.remote.CrtScreen
import nl.dgscope.remote.FrameRate
import nl.dgscope.remote.MeterMode
import nl.dgscope.remote.RemoteState
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.ScopeCommands
import nl.dgscope.remote.TimeLadder
import nl.dgscope.remote.VdivLadder
import nl.dgscope.remote.ladderStep
import nl.dgscope.remote.rememberCrtPower
import org.json.JSONObject

/**
 * The panel app: the same client and functions as the wide app, laid out as
 * the front of the meter. Portrait, a screen on top, four knobs and twelve
 * keys under it, and the readouts at the bottom. The link, the test source and
 * the dialogs live in their own files.
 */
@Composable
fun PanelApp(preview: Boolean, language: String, onLanguage: (String) -> Unit) {
    val context = LocalContext.current
    val prefs = remember { context.getSharedPreferences("dgscope", Context.MODE_PRIVATE) }
    var host by remember { mutableStateOf(prefs.getString("host", "").orEmpty()) }
    var showConnect by remember { mutableStateOf(!preview && host.isEmpty()) }
    var showScan by remember { mutableStateOf(false) }
    var selectedChannel by remember { mutableStateOf(1) }
    var notesOn by remember { mutableStateOf(false) }
    var markersOn by remember { mutableStateOf(false) }
    var markers by remember { mutableStateOf<MarkerPlace?>(null) }
    var plotView by remember { mutableStateOf(PlotView.Time) }
    var mathKind by remember { mutableStateOf(MathKind.Sum) }
    var fftDb by remember { mutableStateOf(true) }
    var testOn by remember { mutableStateOf(preview) }
    // True when VIRTUAL was chosen because the saved server did not answer.
    // Only then does the app switch back on its own.
    var autoVirtual by remember { mutableStateOf(false) }
    // True once the link has answered. A drop after that puts the meter back
    // in VIRTUAL, also long after launch.
    var linkUp by remember { mutableStateOf(false) }
    // A manual tap on VIRTUAL, CONNECT or SCAN keeps the app from switching
    // on its own until the link answers again.
    var autoHold by remember { mutableStateOf(false) }
    var coupledChannels by remember { mutableStateOf(emptySet<Int>()) }
    var localMode by remember { mutableStateOf<MeterMode?>(null) }
    var persistOn by remember { mutableStateOf(false) }
    var averageCount by remember { mutableStateOf(1) }
    var backOn by remember { mutableStateOf(false) }
    var backIndex by remember { mutableStateOf(0) }
    var update by remember { mutableStateOf<AppUpdate?>(null) }
    var checkingVersion by remember { mutableStateOf(true) }
    // The download runs from the settings screen: its percent shows in the
    // key, and a note says what still blocks the install.
    var installPercent by remember { mutableStateOf<Int?>(null) }
    var installNote by remember { mutableStateOf<String?>(null) }
    var showSettings by remember { mutableStateOf(false) }
    var showHelp by remember { mutableStateOf(false) }
    var showMeasure by remember { mutableStateOf(false) }
    var shotBusy by remember { mutableStateOf(false) }
    val state = remember { RemoteState() }
    val rate = remember { FrameRate() }
    val history = remember { FrameHistory() }
    val averageTrace = remember(selectedChannel, averageCount) { SweepAverage() }
    val meter = remember { VirtualMeter() }
    val activity = LocalContext.current as? Activity
    val scope = rememberCoroutineScope()
    val crt = rememberCrtPower()

    val client = rememberPanelClient(state, history, rate)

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
    // 50%: the trigger level to the middle of the trace that the meter shows
    // for the trigger source. The frame holds the min and max of every column.
    val fifty: () -> Unit = {
        val source = state.settings?.trigger?.source ?: 1
        val trace = state.frame?.channels?.firstOrNull { it.channel == source && it.available }
        if (trace == null || trace.points < 1) {
            state.message = "No trace on CH$source to find 50%."
        } else {
            var low = trace.low[0].toDouble()
            var high = trace.high[0].toDouble()
            for (i in 1 until trace.points) {
                if (trace.low[i] < low) low = trace.low[i].toDouble()
                if (trace.high[i] > high) high = trace.high[i].toDouble()
            }
            commands.command("trigger.set", JSONObject().put("level", (low + high) / 2.0))
        }
    }

    val inBackground = rememberPanelLink(client, host, testOn, rate)
    val backgroundNow = rememberUpdatedState(inBackground)

    // A link that is gone leaves the screen empty. The app then runs its own
    // meter and keeps asking for the server; the moment it answers, VIRTUAL
    // goes off and the link returns. The watch covers the start and a link
    // that drops while the app is in use.
    LaunchedEffect(host) {
        if (host.isEmpty()) return@LaunchedEffect
        var wait = 0
        var probe = 0
        linkUp = false
        while (true) {
            delay(1000)
            if (testOn) {
                wait = 0
                if (autoVirtual && !backgroundNow.value) {
                    probe++
                    if (probe >= 5) {
                        probe = 0
                        if (serverReachable(host)) {
                            autoVirtual = false
                            testOn = false
                            state.notice = "Link is back."
                        }
                    }
                }
                continue
            }
            probe = 0
            if (backgroundNow.value) {
                // No switch while the app is not on screen.
                linkUp = false
                wait = 0
                continue
            }
            if (state.connected) {
                linkUp = true
                autoHold = false
                wait = 0
                continue
            }
            // A link that was live and is gone: keep the meter on screen and
            // look for the server from here on.
            if (linkUp) {
                linkUp = false
                testOn = true
                autoVirtual = true
                state.notice = "Link lost. VIRTUAL is on; looking for the server."
                continue
            }
            if (autoHold) continue
            wait++
            if (wait >= 6) {
                testOn = true
                autoVirtual = true
                state.notice = "No link. VIRTUAL is on; looking for the server."
            }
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

    PanelTestSource(
        testOn = testOn,
        inBackground = inBackground,
        meter = meter,
        client = client,
        host = host,
        state = state,
        history = history,
        rate = rate,
    )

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
    val linkNotice = state.status.takeIf { !testOn && !state.connected && it.isNotBlank() }
    val panelNotice = state.message ?: state.notice ?: linkNotice ?: update?.let { "Version " + it.latest + " available" }

    // The meter picks scope, multimeter or generator. The phone follows it and
    // shows the screen that belongs to the mode.
    // The DMM key also switches the meter; the local pick holds the screen
    // while the link restarts, and the meter takes over once it confirms.
    val instrumentMode = state.instrument?.mode ?: MeterMode.Scope
    val mode = localMode ?: instrumentMode
    LaunchedEffect(instrumentMode, localMode) {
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

    // A coupled probe is the trace the user works on in the generator. Keep
    // the scope on that channel, so V/div and position change that trace when
    // the user returns to the scope. With both probes coupled, the last tap
    // above still decides.
    LaunchedEffect(mode, coupledChannels) {
        if (mode == MeterMode.Gen && coupledChannels.size == 1)
            selectedChannel = coupledChannels.first()
    }

    val quit: () -> Unit = {
        scope.launch {
            client.stop()
            crt.powerOff()
            activity?.finish()
        }
    }

    // The update downloads inside the app and goes straight to the installer.
    // Android asks once to allow installs from this app; a release without an
    // APK file still opens its page.
    val installUpdate: () -> Unit = {
        val found = update
        val act = activity
        if (found != null && act != null && installPercent == null) {
            installNote = null
            when {
                found.apkUrl == null -> runCatching {
                    act.startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(found.url)))
                }
                !AppInstall.allowed(act) -> {
                    installNote = "Allow installs from this app, then press INSTALL again."
                    AppInstall.askPermission(act)
                }
                else -> {
                    installPercent = 0
                    AppInstall.download(
                        act,
                        found,
                        onProgress = { percent -> installPercent = percent },
                        onDone = { result ->
                            installPercent = null
                            when (result) {
                                is InstallResult.Ready -> AppInstall.install(act, result.file)
                                InstallResult.NeedsPermission -> {
                                    installNote = "Allow installs from this app, then press INSTALL again."
                                    AppInstall.askPermission(act)
                                }
                                InstallResult.BadHash ->
                                    installNote = "The download is damaged. Try again."
                                InstallResult.Failed ->
                                    installNote = "Could not download the update."
                            }
                        },
                    )
                }
            }
        }
    }

    // The screenshot key copies the window as it stands and shares the picture.
    val shot: () -> Unit = {
        val act = activity
        if (act != null && !shotBusy) {
            shotBusy = true
            capturePanel(act) { bitmap ->
                val saved = saveAndSharePanel(act, bitmap)
                shotBusy = false
                if (saved) state.notice = "Screenshot saved."
                else state.message = "Could not save the screenshot."
            }
        }
    }

    BackHandler {
        when {
            showMeasure -> showMeasure = false
            showHelp -> showHelp = false
            showSettings -> showSettings = false
            mode != MeterMode.Scope -> selectMode(MeterMode.Scope)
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
        BoxWithConstraints(
            // The housing fills the screen, also the strip of the camera
            // cutout; the padding only moves the content at the sides and
            // the bottom.
            Modifier.fillMaxSize().background(ScopeColors.Background)
                .padding(3.dp).panelHousing()
                .panelCutoutPadding().padding(7.dp),
        ) {
            val availableScreen = maxHeight - PanelHeaderHeight - PanelDialsHeight -
                PanelKeysHeight - PanelMeasurementsHeight - PanelGap * 4
            val minimumScreen = 190.dp
            // The plot keeps the full width. A screen that is a little short
            // gives the scope a little less height, so its divisions become
            // slightly lower but the page still fits without scrolling; only
            // a window below the minimum scrolls.
            //
            // The plot has eight vertical divisions. One more pixel for each
            // of them uses the room that the full screen wins, as long as the
            // clamp below still keeps the page free of scrolling.
            val onePixelPerDivision = with(LocalDensity.current) { 8f.toDp() }
            val scopeScreenHeight = minOf(
                availableScreen,
                panelScopeHeight(maxWidth) + onePixelPerDivision,
            ).coerceAtLeast(minimumScreen)
            val compact = mode == MeterMode.Scope && availableScreen < scopeScreenHeight
            val scroll = if (compact) Modifier.verticalScroll(rememberScrollState()) else Modifier
            Column(Modifier.fillMaxSize().then(scroll), verticalArrangement = Arrangement.spacedBy(PanelGap)) {
                PanelHeader(
                    state, testOn, mode, notesOn, mode == MeterMode.Scope,
                    { openNotes() }, { showSettings = true }, { showHelp = true }, quit, autoVirtual,
                )
                when (mode) {
                    MeterMode.Dmm -> PanelDmm(
                        state.instrument?.takeIf { it.mode == MeterMode.Dmm }, commands,
                        state.message ?: state.notice,
                        { selectMode(MeterMode.Scope) },
                        Modifier.weight(1f),
                    )
                    MeterMode.Gen -> PanelGenerator(
                        state.instrument?.takeIf { it.mode == MeterMode.Gen }?.gen, testOn, coupledChannels,
                        state.message ?: state.notice, commands,
                        onCouple = { channel, on ->
                            coupledChannels =
                                if (on) coupledChannels + channel else coupledChannels - channel
                            meter.setCoupled(channel, on)
                            // The probe tap also chooses that channel for the scope.
                            // V/div and position then work on the trace that follows
                            // the generator, not on the other channel.
                            selectedChannel = channel
                        },
                        onScope = { selectMode(MeterMode.Scope) },
                        modifier = Modifier.weight(1f),
                    )
                    MeterMode.Scope -> {
                        PanelScopeScreen(
                            state, rate, plotView, span, if (notesOn) null else panelNotice,
                            Modifier.height(scopeScreenHeight),
                        ) {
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
                                modifier = Modifier.fillMaxSize(),
                            )
                            if (notesOn)
                                ChalkBoard(
                                    onDone = { notesOn = false },
                                    modifier = Modifier.fillMaxSize(),
                                )
                        }
                        PanelKnobs(state, commands, selectedChannel, stepVdiv, stepTime)
                        PanelKeyCards(
                            state, commands, selectedChannel,
                            markersOn, testOn, plotView, persistOn, averageCount, backOn,
                            onSelect = { selectedChannel = it },
                            onSettings = { showSettings = true },
                            onGenerator = { selectMode(MeterMode.Gen) },
                            onMarkers = { markersOn = !markersOn },
                            onPlace = {
                                markersOn = true
                                markers = autoPlaceMarkers(
                                    state.frame, selectedChannel, triggerLevel, rising, markerPeriod, span,
                                ) ?: MarkerPlace(0.25f, 0.75f)
                            },
                            onFft = { plotView = if (plotView == PlotView.Spectrum) PlotView.Time else PlotView.Spectrum },
                            onMath = { plotView = if (plotView == PlotView.Math) PlotView.Time else PlotView.Math },
                            onDmm = { selectMode(MeterMode.Dmm) },
                            onTest = {
                                testOn = !testOn
                                autoVirtual = false
                                autoHold = true
                                linkUp = false
                            },
                            onPersist = { persistOn = !persistOn },
                            onAverage = { averageCount = if (averageCount >= 64) 1 else averageCount * 4 },
                            onBack = {
                                backOn = !backOn
                                backIndex = 0
                                plotView = PlotView.Time
                            },
                            onFifty = fifty,
                            onMeasure = { showMeasure = true },
                            onShot = shot,
                        )
                        PanelReadings(state, selectedChannel)
                    }
                }
            }
        }

        if (showConnect || showScan) {
            PanelConnectOverlays(
                host = host,
                showConnect = showConnect,
                showScan = showScan,
                onHost = { host = it },
                onConnect = {
                    prefs.edit().putString("host", host).apply()
                    showConnect = false
                    testOn = false
                    autoVirtual = false
                    autoHold = true
                    linkUp = false
                    client.start(host)
                },
                onOpenScan = { showScan = true },
                onCloseConnect = { if (host.isNotEmpty()) showConnect = false },
                onScanned = { scanned ->
                    host = scanned
                    prefs.edit().putString("host", scanned).apply()
                    showScan = false
                    showConnect = false
                    testOn = false
                    autoVirtual = false
                    autoHold = true
                    linkUp = false
                    client.start(scanned)
                },
                onCloseScan = { showScan = false },
            )
        }

        if (showHelp) {
            PanelHelp(mode) { showHelp = false }
        }

        if (showSettings) {
            PanelSettingsOverlay(
        language = language,
        onLanguage = onLanguage,
                host = host,
                update = update,
                checking = checkingVersion,
                installing = installPercent,
                installNote = installNote,
                onCheck = {
                    checkingVersion = true
                    UpdateCheck.check(context) { found ->
                        update = found
                        checkingVersion = false
                    }
                },
                onInstall = installUpdate,
                onConnect = {
                    showSettings = false
                    showConnect = true
                },
                onScan = {
                    showSettings = false
                    showScan = true
                },
                onClose = { showSettings = false },
            )
        }

        if (showMeasure) {
            PanelMeasure(
                host = if (!testOn && state.connected) host else "",
                state = state,
                markersOn = markersOn,
                markerTime = markerTime,
                delta1 = place?.let { markerDelta(state.frame, 1, it) },
                delta2 = place?.let { markerDelta(state.frame, 2, it) },
                onClose = { showMeasure = false },
            )
        }
    }
}
