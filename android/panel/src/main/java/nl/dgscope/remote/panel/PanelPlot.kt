package nl.dgscope.remote.panel

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.gestures.awaitEachGesture
import androidx.compose.foundation.gestures.awaitFirstDown
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.clipToBounds
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.PathEffect
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.toArgb
import androidx.compose.ui.graphics.nativeCanvas
import androidx.compose.ui.hapticfeedback.HapticFeedbackType
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.input.pointer.positionChange
import androidx.compose.ui.platform.LocalHapticFeedback
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.delay
import nl.dgscope.remote.RemoteState
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.formatValue
import kotlin.math.abs
import kotlin.math.ceil
import kotlin.math.log10
import kotlin.math.max
import kotlin.math.roundToInt

private const val COLUMNS = 10
private const val ROWS = 8

/** The screen of the meter: grid, both traces, the trigger marks and the readouts. */
@Composable
fun PanelPlot(
    state: RemoteState,
    selectedChannel: Int,
    view: PlotView = PlotView.Time,
    mathKind: MathKind = MathKind.Sum,
    fftDb: Boolean = true,
    markers: MarkerPlace? = null,
    markerTime: Double? = null,
    persist: Boolean = false,
    average: FloatArray? = null,
    back: BackView? = null,
    onMarkers: (MarkerPlace) -> Unit = {},
    onToggleFftScale: () -> Unit = {},
    onNextMath: () -> Unit = {},
    onTimeStep: (Int) -> Unit = {},
    onVdivStep: (Int) -> Unit = {},
    onOffset: (Double) -> Unit = {},
    onBackStep: (Int) -> Unit = {},
    onLive: () -> Unit = {},
    modifier: Modifier = Modifier,
) {
    val settings = state.settings
    val liveFrame = state.frame
    val frame = back?.frame ?: liveFrame
    val channel = settings?.channels?.firstOrNull { it.channel == selectedChannel }
    val accent = if (selectedChannel == 1) ScopeColors.Channel1 else ScopeColors.Channel2
    val trace = frame?.channels?.firstOrNull { it.channel == selectedChannel }
    val haptic = LocalHapticFeedback.current

    // Nabeeld: the last sweeps stay on the screen as fading lines, so an event
    // that the next frame already replaced still shows. A roll-back keeps its
    // own frozen picture, so the ring stays still there.
    val ghosts = remember { GhostRing() }
    remember(frame?.seq, persist, view, selectedChannel, back != null) {
        if (!persist || view != PlotView.Time || back != null) ghosts.clear()
        else ghosts.push(frame?.channels?.firstOrNull { it.channel == selectedChannel })
    }

    val span = (settings?.timebase ?: 0.0) * 10.0
    val timeView = view == PlotView.Time
    val fft = if (view == PlotView.Spectrum) {
        remember(frame?.seq, selectedChannel, span) { spectrum(frame, selectedChannel, span) }
    } else {
        null
    }
    val math = if (view == PlotView.Math) {
        remember(frame?.seq, mathKind) { mathTrace(frame, mathKind) }
    } else {
        null
    }
    val fftViewHz = fft?.let {
        val anchor = max(it.peakHz, it.binHz)
        if (anchor > 0.0) minOf(it.maxHz, anchor * 10.0) else it.maxHz
    }
    val delta1 = markers?.let { markerDelta(frame, 1, it) }
    val delta2 = markers?.let { markerDelta(frame, 2, it) }

    // A hold and drag on the screen moves the chosen trace up or down. The
    // trace follows the finger at once, and the new position goes out once,
    // when the finger lifts. A drag that starts in the strip under the top
    // edge grabs A or B instead, snaps to a sample and leaves the trace alone.
    var dragVolts by remember { mutableStateOf(0.0) }
    var sent by remember { mutableStateOf<Double?>(null) }
    val offsetNow = rememberUpdatedState(channel?.offset ?: 0.0)
    val vdivNow = rememberUpdatedState(trace?.vdiv ?: channel?.vdiv ?: 0.5)
    val frameOffsetNow = rememberUpdatedState(trace?.offset)
    val sendOffset = rememberUpdatedState(onOffset)
    val tapTime = rememberUpdatedState(onTimeStep)
    val tapVdiv = rememberUpdatedState(onVdivStep)
    val markerNow = rememberUpdatedState(markers)
    val traceNow = rememberUpdatedState(trace)
    val moveMarker = rememberUpdatedState(onMarkers)
    val toggleFft = rememberUpdatedState(onToggleFftScale)
    val nextMath = rememberUpdatedState(onNextMath)
    val backNow = rememberUpdatedState(back)
    val stepBack = rememberUpdatedState(onBackStep)
    val goLive = rememberUpdatedState(onLive)

    // Keep the trace where the finger left it until the frames carry the new
    // position, so it does not jump back while the set travels. A set that the
    // meter clamps away gives up after a second.
    LaunchedEffect(sent) {
        val want = sent ?: return@LaunchedEffect
        repeat(30) {
            delay(40)
            val seen = frameOffsetNow.value
            if (seen != null && abs(seen - want) < 1e-4) {
                sent = null
                return@LaunchedEffect
            }
        }
        sent = null
    }

    val shift = if (sent != null) sent!! - (trace?.offset ?: 0.0) else dragVolts

    Box(
        modifier
            .background(ScopeColors.Background)
            .clipToBounds()
            .pointerInput(view) {
                awaitEachGesture {
                    val down = awaitFirstDown(requireUnconsumed = false)
                    down.consume()
                    val started = System.currentTimeMillis()
                    val holdMs = viewConfiguration.longPressTimeoutMillis
                    val slop = viewConfiguration.touchSlop
                    val band = 26.dp.toPx()
                    val place = markerNow.value

                    // Roll-back: a drag walks through the last frames and a
                    // tap returns to the live trace. No marker and no trace
                    // move here, so nothing fights the history.
                    if (backNow.value != null) {
                        val stepPx = 16.dp.toPx()
                        var travel = 0f
                        var done = 0
                        var moved = false
                        while (true) {
                            val event = awaitPointerEvent()
                            val change = event.changes.firstOrNull { it.id == down.id } ?: break
                            if (!change.pressed) {
                                change.consume()
                                break
                            }
                            val delta = change.positionChange()
                            change.consume()
                            travel += delta.x
                            if (abs(travel) > slop) moved = true
                            val want = (travel / stepPx).toInt()
                            if (want != done) {
                                stepBack.value(want - done)
                                done = want
                            }
                        }
                        if (!moved) goLive.value()
                        return@awaitEachGesture
                    }

                    // A down on or near a marker line grabs it, over the whole
                    // height of the line, so the line itself is the handle. A
                    // down in the top strip takes the nearest of the two.
                    var grabbed = -1
                    if (timeView && place != null) {
                        val width = size.width.toFloat()
                        val reach = 24.dp.toPx()
                        val da = abs(down.position.x - place.a * width)
                        val db = abs(down.position.x - place.b * width)
                        if (down.position.y <= band || da <= reach || db <= reach)
                            grabbed = if (da <= db) 0 else 1
                    }
                    var markerA = place?.a ?: 0f
                    var markerB = place?.b ?: 1f
                    var lastIndex = -1

                    fun placeMarker() {
                        val width = size.width.toFloat()
                        if (width <= 0f) return
                        val fraction = snapMarker(down.position.x / width, traceNow.value)
                        val points = traceNow.value?.points ?: 0
                        val index = if (points > 1) (fraction * (points - 1)).roundToInt() else 0
                        if (index != lastIndex) {
                            lastIndex = index
                            haptic.performHapticFeedback(HapticFeedbackType.TextHandleMove)
                        }
                        if (grabbed == 0) markerA = fraction else markerB = fraction
                        moveMarker.value(MarkerPlace(markerA, markerB))
                    }
                    if (grabbed >= 0) placeMarker()

                    var travel = Offset.Zero
                    var moved = false
                    var holding = false
                    var volts = 0.0
                    while (true) {
                        val event = awaitPointerEvent()
                        val change = event.changes.firstOrNull { it.id == down.id } ?: break
                        if (!change.pressed) {
                            change.consume()
                            break
                        }
                        val delta = change.positionChange()
                        change.consume()
                        travel += delta
                        if (travel.getDistance() > slop)
                            moved = true
                        if (grabbed >= 0) {
                            if (change.position.x != down.position.x) {
                                val width = size.width.toFloat()
                                if (width > 0f) {
                                    val fraction = snapMarker(
                                        change.position.x / width,
                                        traceNow.value,
                                    )
                                    val points = traceNow.value?.points ?: 0
                                    val index = if (points > 1)
                                        (fraction * (points - 1)).roundToInt() else 0
                                    if (index != lastIndex) {
                                        lastIndex = index
                                        haptic.performHapticFeedback(HapticFeedbackType.TextHandleMove)
                                    }
                                    if (grabbed == 0) markerA = fraction else markerB = fraction
                                    moveMarker.value(MarkerPlace(markerA, markerB))
                                }
                            }
                            continue
                        }
                        if (!holding && !moved && System.currentTimeMillis() - started >= holdMs) {
                            holding = true
                            sent = null
                            haptic.performHapticFeedback(HapticFeedbackType.LongPress)
                        }
                        if (holding) {
                            val perDiv = size.height / ROWS.toFloat()
                            val vdiv = vdivNow.value.toFloat()
                            if (perDiv > 0f && vdiv > 0f) {
                                volts -= delta.y * vdiv / perDiv
                                dragVolts = volts
                            }
                        }
                    }
                    if (grabbed >= 0) {
                        // The marker drag ends with the finger; nothing to send.
                    } else if (holding) {
                        val vdiv = vdivNow.value
                        if (abs(volts) > 0.01 * vdiv) {
                            val want = offsetNow.value + volts
                            sent = want
                            sendOffset.value(want)
                        }
                        dragVolts = 0.0
                    } else if (!moved && System.currentTimeMillis() - started < holdMs) {
                        if (!timeView) {
                            if (view == PlotView.Spectrum) toggleFft.value()
                            else nextMath.value()
                        } else {
                            val dx = down.position.x - size.width / 2f
                            val dy = down.position.y - size.height / 2f
                            if (abs(dx) >= abs(dy))
                                tapTime.value(if (dx < 0f) -1 else 1)
                            else
                                tapVdiv.value(if (dy < 0f) 1 else -1)
                        }
                    }
                }
            },
    ) {
        Canvas(Modifier.fillMaxSize()) {
            val width = size.width
            val height = size.height
            if (width <= 0f || height <= 0f) return@Canvas
            val heightPerDiv = height / ROWS
            val widthPerDiv = width / COLUMNS
            val axisVdiv = (trace?.vdiv ?: channel?.vdiv ?: 0.5).let { if (it > 0) it else 0.5 }
            val axisOffset = (trace?.offset ?: channel?.offset ?: 0.0) + shift
            val zeroY = height / 2f - (axisOffset / axisVdiv).toFloat() * heightPerDiv
            val zeroVisible = timeView && zeroY in 0f..height
            val axisX = width / 2f

            for (i in 0..COLUMNS) {
                val x = i * widthPerDiv
                drawLine(
                    if (i == COLUMNS / 2) ScopeColors.GridAxis else ScopeColors.Grid,
                    Offset(x, 0f),
                    Offset(x, height),
                    strokeWidth = (if (i == COLUMNS / 2) 0.8.dp else 0.6.dp).toPx(),
                )
            }
            for (j in 0..ROWS) {
                val y = j * heightPerDiv
                drawLine(
                    if (j == ROWS / 2 && !zeroVisible) ScopeColors.GridAxis else ScopeColors.Grid,
                    Offset(0f, y),
                    Offset(width, y),
                    strokeWidth = 0.6.dp.toPx(),
                )
            }

            if (timeView) {
                val tick = 1.35.dp.toPx()
                val tickStroke = 0.55.dp.toPx()
                for (i in 1 until ROWS * 5) {
                    val y = i * heightPerDiv / 5
                    drawLine(ScopeColors.GridAxis, Offset(axisX - tick, y), Offset(axisX + tick, y), tickStroke)
                }
                if (zeroVisible) {
                    drawLine(ScopeColors.GridAxis, Offset(0f, zeroY), Offset(width, zeroY), 0.8.dp.toPx())
                    for (i in 1 until COLUMNS * 5) {
                        val x = i * widthPerDiv / 5
                        drawLine(ScopeColors.GridAxis, Offset(x, zeroY - tick), Offset(x, zeroY + tick), tickStroke)
                    }
                }

                if (persist && back == null) {
                    ghosts.each { ghost, alpha ->
                        val vdiv = if (ghost.vdiv > 0f) ghost.vdiv else 0.5f
                        val scale = heightPerDiv / vdiv
                        val count = ghost.values.size
                        val stepX = if (count > 1) width / (count - 1) else width
                        val stepIndex = max(1, count / 300)
                        val path = Path()
                        var i = 0
                        while (i < count) {
                            val x = i * stepX
                            val y = height / 2f - (ghost.values[i] + shift.toFloat()) * scale
                            if (i == 0) path.moveTo(x, y) else path.lineTo(x, y)
                            i += stepIndex
                        }
                        val ink = if (selectedChannel == 1) ScopeColors.Channel1 else ScopeColors.Channel2
                        drawPath(path, ink.copy(alpha = alpha), style = Stroke(width = 1.2f))
                    }
                }
                frame?.channels?.forEach { line ->
                    if (!line.available || line.points < 1) return@forEach
                    val ink = if (line.channel == 1) ScopeColors.Channel1 else ScopeColors.Channel2
                    val color = if (average != null && line.channel == selectedChannel)
                        ink.copy(alpha = 0.3f) else ink
                    val slide = if (line.channel == selectedChannel) shift else 0.0
                    val base = (line.offset + slide).toFloat()
                    val vdiv = if (line.vdiv > 0.0) line.vdiv.toFloat() else 0.5f
                    val scale = heightPerDiv / vdiv
                    val count = line.points
                    val stepX = if (count > 1) width / (count - 1) else width
                    val path = Path()
                    for (i in 0 until count) {
                        val x = i * stepX
                        val high = height / 2f - (line.high[i] + base) * scale
                        val low = height / 2f - (line.low[i] + base) * scale
                        if (high - low > 1.5f)
                            drawLine(color.copy(alpha = color.alpha * 0.60f),
                                Offset(x, high), Offset(x, low), strokeWidth = 0.6.dp.toPx())
                        val middle = (high + low) / 2f
                        if (i == 0) path.moveTo(x, middle) else path.lineTo(x, middle)
                    }
                    drawPath(path, color.copy(alpha = color.alpha * 0.14f), style = Stroke(width = 4.5.dp.toPx()))
                    drawPath(path, color.copy(alpha = color.alpha * 0.24f), style = Stroke(width = 2.6.dp.toPx()))
                    drawPath(path, color, style = Stroke(width = 1.5.dp.toPx()))
                }

                // The average line sits on top of the dimmed live trace, in the
                // colour of the channel it belongs to.
                if (average != null) {
                    val selected = frame?.channels?.firstOrNull { it.channel == selectedChannel }
                    val vdiv = (selected?.vdiv ?: 0.5).toFloat().let { if (it > 0f) it else 0.5f }
                    val scale = heightPerDiv / vdiv
                    val count = average.size
                    val stepX = if (count > 1) width / (count - 1) else width
                    val path = Path()
                    for (i in 0 until count) {
                        val x = i * stepX
                        val y = height / 2f - average[i] * scale
                        if (i == 0) path.moveTo(x, y) else path.lineTo(x, y)
                    }
                    drawPath(
                        path,
                        if (selectedChannel == 1) ScopeColors.Channel1 else ScopeColors.Channel2,
                        style = Stroke(width = 2.4f),
                    )
                }

                if (settings != null) {
                    val source = settings.trigger.source
                    val sourceTrace = frame?.channels?.firstOrNull { it.channel == source }
                    val sourceChannel = settings.channels.firstOrNull { it.channel == source }
                    val vdiv = (sourceTrace?.vdiv ?: sourceChannel?.vdiv ?: 0.5).toFloat()
                    if (vdiv > 0f) {
                        val slide = if (settings.trigger.source == selectedChannel) shift else 0.0
                        val offset = ((sourceTrace?.offset ?: sourceChannel?.offset ?: 0.0) + slide).toFloat()
                        val levelY = height / 2f - (settings.trigger.level.toFloat() + offset) * (heightPerDiv / vdiv)
                        val tip = 3.dp.toPx()
                        val y = levelY.coerceIn(tip, height - tip)
                        val color = ScopeColors.Trigger
                        if (levelY in 0f..height) {
                            drawLine(color.copy(alpha = 0.58f), Offset(0f, y), Offset(width, y), 0.7.dp.toPx(),
                                pathEffect = PathEffect.dashPathEffect(floatArrayOf(2.4.dp.toPx(), 2.4.dp.toPx())))
                        }
                        val left = Path().apply {
                            moveTo(0f, y - tip)
                            lineTo(tip, y)
                            lineTo(0f, y + tip)
                            close()
                        }
                        val right = Path().apply {
                            moveTo(width, y - tip)
                            lineTo(width - tip, y)
                            lineTo(width, y + tip)
                            close()
                        }
                        drawPath(left, color)
                        drawPath(right, color)
                    }
                }

                if (markers != null && back == null) {
                    val xa = markers.a.coerceIn(0f, 1f) * width
                    val xb = markers.b.coerceIn(0f, 1f) * width
                    val dash = PathEffect.dashPathEffect(floatArrayOf(2.4.dp.toPx(), 2.4.dp.toPx()))
                    drawLine(ScopeColors.Accent, Offset(xa, 0f), Offset(xa, height), 0.9.dp.toPx(), pathEffect = dash)
                    drawLine(ScopeColors.Accent, Offset(xb, 0f), Offset(xb, height), 0.9.dp.toPx(), pathEffect = dash)
                    // Tag the bottom of the guides, clear of the readout cards.
                    val handleFill = android.graphics.Paint().apply {
                        color = ScopeColors.Background.toArgb()
                        isAntiAlias = true
                    }
                    val handleInk = android.graphics.Paint().apply {
                        color = ScopeColors.Accent.toArgb()
                        textSize = 8.sp.toPx()
                        isAntiAlias = true
                        textAlign = android.graphics.Paint.Align.CENTER
                        typeface = android.graphics.Typeface.create(
                            android.graphics.Typeface.MONOSPACE,
                            android.graphics.Typeface.BOLD,
                        )
                    }
                    val y = height - 16.dp.toPx()
                    val tag = 12.dp.toPx()
                    for ((text, x) in listOf("A" to xa, "B" to xb)) {
                        val at = x.coerceIn(tag / 2f, width - tag / 2f)
                        val left = at - tag / 2f
                        drawContext.canvas.nativeCanvas.drawRect(left, y, left + tag, y + tag, handleFill)
                        drawRect(ScopeColors.Accent.copy(alpha = 0.75f), Offset(left, y), Size(tag, tag),
                            style = Stroke(0.6.dp.toPx()))
                        val baseline = y + tag / 2f - (handleInk.ascent() + handleInk.descent()) / 2f
                        drawContext.canvas.nativeCanvas.drawText(text, at, baseline, handleInk)
                    }
                }
                val tip = 4.dp.toPx()
                val timeOrigin = Path().apply {
                    moveTo(axisX - tip, 0f)
                    lineTo(axisX + tip, 0f)
                    lineTo(axisX, tip * 1.5f)
                    close()
                }
                drawPath(timeOrigin, ScopeColors.Trigger)
                val axisInk = android.graphics.Paint(android.graphics.Paint.ANTI_ALIAS_FLAG).apply {
                    textSize = 8.sp.toPx()
                    typeface = android.graphics.Typeface.MONOSPACE
                }
                for (division in 0..ROWS step 2) {
                    val value = (ROWS / 2 - division) * axisVdiv - axisOffset
                    val volts = if (abs(value) < axisVdiv * 0.001) 0.0 else value
                    val label = (if (volts > 0) "+" else "") + compactPanelReading(volts, "V").replace('-', '−')
                    val y = (division * heightPerDiv).coerceIn(6.dp.toPx(), height - 6.dp.toPx())
                    axisInk.color = (if (volts == 0.0) accent else ScopeColors.TextDim).toArgb()
                    drawContext.canvas.nativeCanvas.drawText(label, 4.dp.toPx(),
                        y - (axisInk.ascent() + axisInk.descent()) / 2f, axisInk)
                }
            } else if (fft != null) {
                val count = fft.amplitude.size
                // A square wave puts harmonics across the whole band, so the
                // full band would be a comb with no readable fundamental. Show
                // one decade around the strongest peak instead.
                val viewHz = fftViewHz ?: fft.maxHz
                val last = minOf(
                    count - 1,
                    max(1, ceil(viewHz / max(fft.binHz, 1e-9)).toInt()),
                )
                val topDb = if (fftDb)
                    max(0.0, ceil(20.0 * log10(max(fft.peak, 1e-9)) / 20.0) * 20.0)
                else 0.0
                val bottomDb = topDb - 100.0
                val linearTop = max(fft.peak, 1e-9)
                val path = Path()
                for (k in 1..last) {
                    val x = (k * fft.binHz / max(viewHz, 1e-9) * width).toFloat()
                    val level = fft.amplitude[k].toDouble()
                    val y = if (fftDb) {
                        val db = 20.0 * log10(max(level, 1e-12))
                        val share = ((db - bottomDb) / (topDb - bottomDb)).coerceIn(0.0, 1.0)
                        (height - share * height * 0.96).toFloat()
                    } else {
                        (height - (level / linearTop).coerceIn(0.0, 1.0) * height * 0.96).toFloat()
                    }
                    if (k == 1) path.moveTo(x, y) else path.lineTo(x, y)
                }
                drawPath(path, ScopeColors.Accent, style = Stroke(width = 1.8f))
                if (fft.peakHz > 0.0) {
                    val x = (fft.peakHz / max(viewHz, 1e-9)).coerceIn(0.0, 1.0) * width
                    drawLine(
                        ScopeColors.Run,
                        Offset(x.toFloat(), 0f),
                        Offset(x.toFloat(), height),
                        1.2f,
                        pathEffect = PathEffect.dashPathEffect(floatArrayOf(5f, 5f), 0f),
                    )
                }
            } else if (math != null) {
                val count = math.values.size
                val stepX = if (count > 1) width / (count - 1) else width
                val scale = heightPerDiv / math.vdiv
                val path = Path()
                for (i in 0 until count) {
                    val x = i * stepX
                    val y = (height / 2f - (math.values[i] + math.offset).toFloat() * scale.toFloat())
                        .coerceIn(0f, height)
                    if (i == 0) path.moveTo(x, y) else path.lineTo(x, y)
                }
                drawPath(path, ScopeColors.Run, style = Stroke(width = 2f))
            }

            // The frame keeps the picture in: a trace that runs past the top
            // or bottom edge stops at the border and never covers the panel
            // under it.
            drawRect(
                color = ScopeColors.Frame,
                topLeft = Offset(1f, 1f),
                size = Size((width - 2f).coerceAtLeast(0f), (height - 2f).coerceAtLeast(0f)),
                style = Stroke(width = 2f),
            )
        }

        if (back != null) {
            Column(
                Modifier.align(Alignment.TopEnd).padding(8.dp),
                horizontalAlignment = Alignment.End,
                verticalArrangement = Arrangement.spacedBy(1.dp),
            ) {
                Text("HISTORY", color = ScopeColors.Accent, fontSize = 10.sp, lineHeight = 12.sp, fontWeight = FontWeight.Bold, fontFamily = FontFamily.Monospace)
                Text(formatValue(back.age, "s") + " ago", color = ScopeColors.Text, fontSize = 11.sp, lineHeight = 13.sp, fontFamily = FontFamily.Monospace)
                Text("seq " + back.frame.seq, color = ScopeColors.TextDim, fontSize = 9.sp, lineHeight = 11.sp, fontFamily = FontFamily.Monospace)
            }
        } else if (timeView) {
            // Each channel owns a corner: CH1 at the top left and CH2 at the
            // top right, both in the colour of their trace and with the same
            // lines, so the two read the same way.
            ChannelReadout(
                channel = 1,
                values = state.measures[1],
                alignment = Alignment.Start,
                modifier = Modifier.align(Alignment.TopStart).padding(start = 22.dp, top = 8.dp),
            )
            ChannelReadout(
                channel = 2,
                values = state.measures[2],
                alignment = Alignment.End,
                modifier = Modifier.align(Alignment.TopEnd).padding(end = 8.dp, top = 8.dp),
            )
        } else {
            Column(
                Modifier.align(Alignment.TopEnd).padding(8.dp),
                horizontalAlignment = Alignment.End,
                verticalArrangement = Arrangement.spacedBy(1.dp),
            ) {
                when (view) {
                    PlotView.Spectrum -> {
                        Text(
                            "FFT CH$selectedChannel",
                            color = ScopeColors.Accent,
                            fontSize = 10.sp,
                            lineHeight = 12.sp,
                            fontWeight = FontWeight.Bold,
                            fontFamily = FontFamily.Monospace,
                        )
                        Text(
                            "PEAK " + formatValue(fft?.peakHz, "Hz"),
                            color = ScopeColors.Text,
                            fontSize = 11.sp,
                            lineHeight = 13.sp,
                            fontFamily = FontFamily.Monospace,
                        )
                        Text(
                            formatValue(fft?.peak, "V") + (if (fftDb) " · dBV" else " · lin"),
                            color = ScopeColors.TextDim,
                            fontSize = 9.sp,
                            lineHeight = 11.sp,
                            fontFamily = FontFamily.Monospace,
                        )
                    }
                    PlotView.Math -> {
                        Text(
                            "MATH " + mathKind.label,
                            color = ScopeColors.Run,
                            fontSize = 10.sp,
                            lineHeight = 12.sp,
                            fontWeight = FontWeight.Bold,
                            fontFamily = FontFamily.Monospace,
                        )
                        Text(
                            "Vpp " + formatValue(math?.vpp, "V"),
                            color = ScopeColors.Text,
                            fontSize = 11.sp,
                            lineHeight = 13.sp,
                            fontFamily = FontFamily.Monospace,
                        )
                        Text(
                            formatValue(math?.vdiv, "V/div"),
                            color = ScopeColors.TextDim,
                            fontSize = 9.sp,
                            lineHeight = 11.sp,
                            fontFamily = FontFamily.Monospace,
                        )
                    }
                    PlotView.Time -> Unit
                }
            }
        }
        if (view != PlotView.Time) {
            Text(
                if (view == PlotView.Spectrum)
                    "Hann · 0–" + formatValue(fftViewHz, "Hz") + " · tap: " + (if (fftDb) "lin" else "dB")
                else
                    "tap: next math · CH1+CH2, CH1−CH2, −CH1",
                color = ScopeColors.TextDim,
                fontSize = 9.sp,
                lineHeight = 11.sp,
                fontFamily = FontFamily.Monospace,
                modifier = Modifier.align(Alignment.BottomStart).padding(horizontal = 8.dp, vertical = 4.dp),
            )
        }

        if (timeView && back == null && markers != null) {
            // The marker numbers keep the bottom left corner.
            Column(
                Modifier.align(Alignment.BottomStart).padding(start = 12.dp, bottom = 23.dp)
                    .clip(RoundedCornerShape(4.dp))
                    .background(ScopeColors.Background.copy(alpha = 0.95f))
                    .border(0.7.dp, ScopeColors.Accent.copy(alpha = 0.55f), RoundedCornerShape(4.dp))
                    .padding(horizontal = 5.dp, vertical = 3.dp),
                verticalArrangement = Arrangement.spacedBy(1.dp),
            ) {
                Text(
                    "ΔT " + formatValue(markerTime, "s") + " · 1/ΔT " +
                        formatValue(markerTime?.takeIf { it != 0.0 }?.let { 1.0 / abs(it) }, "Hz"),
                    color = ScopeColors.Accent,
                    fontSize = 9.sp,
                    lineHeight = 11.sp,
                    fontFamily = FontFamily.Monospace,
                )
                Text(
                    "ΔV CH1 " + formatValue(delta1, "V") + " · CH2 " + formatValue(delta2, "V"),
                    color = ScopeColors.Accent,
                    fontSize = 9.sp,
                    lineHeight = 11.sp,
                    fontFamily = FontFamily.Monospace,
                )
            }
        }
        if (back != null) {
            Text(
                "tap: back to live",
                color = ScopeColors.TextDim,
                fontSize = 9.sp,
                lineHeight = 11.sp,
                fontFamily = FontFamily.Monospace,
                modifier = Modifier.align(Alignment.BottomStart).padding(horizontal = 8.dp, vertical = 4.dp),
            )
        }

    }
}

/** A channel's numbers in its own corner, all in the colour of its trace. */
@Composable
private fun ChannelReadout(
    channel: Int,
    values: Map<String, Double>?,
    alignment: Alignment.Horizontal,
    modifier: Modifier = Modifier,
) {
    val ink = if (channel == 1) ScopeColors.Channel1 else ScopeColors.Channel2
    Column(
        modifier.clip(RoundedCornerShape(4.dp)).background(ScopeColors.Background.copy(alpha = 0.92f))
            .padding(horizontal = 5.dp, vertical = 3.dp),
        horizontalAlignment = alignment,
        verticalArrangement = Arrangement.spacedBy(1.dp),
    ) {
        Text(
            "CH$channel",
            color = ink,
            fontSize = 10.sp,
            lineHeight = 12.sp,
            fontWeight = FontWeight.Bold,
            fontFamily = FontFamily.Monospace,
        )
        Text(
            "Vpp " + formatValue(values?.get("vpp"), "V"),
            color = ink,
            fontSize = 10.sp,
            lineHeight = 12.sp,
            fontWeight = FontWeight.SemiBold,
            fontFamily = FontFamily.Monospace,
        )
        Text(
            "RMS " + formatValue(values?.get("vrms"), "V"),
            color = ink,
            fontSize = 10.sp,
            lineHeight = 12.sp,
            fontWeight = FontWeight.SemiBold,
            fontFamily = FontFamily.Monospace,
        )
        Text(
            scopeReading(values?.get("frequency"), "Hz"),
            color = ink,
            fontSize = 10.sp,
            lineHeight = 12.sp,
            fontWeight = FontWeight.SemiBold,
            fontFamily = FontFamily.Monospace,
        )
    }
}
