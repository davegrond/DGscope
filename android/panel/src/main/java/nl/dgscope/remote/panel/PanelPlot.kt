package nl.dgscope.remote.panel

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.gestures.awaitEachGesture
import androidx.compose.foundation.gestures.awaitFirstDown
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.material3.Text
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.runtime.setValue
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.PathEffect
import androidx.compose.ui.graphics.nativeCanvas
import androidx.compose.ui.graphics.drawscope.Stroke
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

private const val COLUMNS = 10
private const val ROWS = 8

/** The screen of the meter: grid, both traces, the trigger marks and the readouts. */
@Composable
fun PanelPlot(
    state: RemoteState,
    selectedChannel: Int,
    markers: MarkerPlace? = null,
    markerTime: Double? = null,
    onTimeStep: (Int) -> Unit = {},
    onVdivStep: (Int) -> Unit = {},
    onOffset: (Double) -> Unit = {},
    modifier: Modifier = Modifier,
) {
    val settings = state.settings
    val frame = state.frame
    val channel = settings?.channels?.firstOrNull { it.channel == selectedChannel }
    val values = state.measures[selectedChannel]
    val accent = if (selectedChannel == 1) ScopeColors.Channel1 else ScopeColors.Channel2
    val trace = frame?.channels?.firstOrNull { it.channel == selectedChannel }
    val haptic = LocalHapticFeedback.current

    // A hold and drag on the screen moves the chosen trace up or down. The
    // trace follows the finger at once, and the new position goes out once,
    // when the finger lifts. A hold that does not move sends nothing and does
    // not step the time base or the V/div.
    var dragVolts by remember { mutableStateOf(0.0) }
    var sent by remember { mutableStateOf<Double?>(null) }
    val offsetNow = rememberUpdatedState(channel?.offset ?: 0.0)
    val vdivNow = rememberUpdatedState(trace?.vdiv ?: channel?.vdiv ?: 0.5)
    val frameOffsetNow = rememberUpdatedState(trace?.offset)
    val sendOffset = rememberUpdatedState(onOffset)
    val tapTime = rememberUpdatedState(onTimeStep)
    val tapVdiv = rememberUpdatedState(onVdivStep)

    // Keep the trace where the finger left it until the frames carry the new
    // position, so it does not jump back while the set travels. A set that the
    // meter clamps away gives up after a second.
    LaunchedEffect(sent) {
        val want = sent ?: return@LaunchedEffect
        repeat(30) {
            delay(40)
            val seen = frameOffsetNow.value
            if (seen != null && kotlin.math.abs(seen - want) < 1e-4) {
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
            .pointerInput(Unit) {
                awaitEachGesture {
                    val down = awaitFirstDown(requireUnconsumed = false)
                    down.consume()
                    val started = System.currentTimeMillis()
                    val holdMs = viewConfiguration.longPressTimeoutMillis
                    val slop = viewConfiguration.touchSlop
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
                    if (holding) {
                        val vdiv = vdivNow.value
                        if (kotlin.math.abs(volts) > 0.01 * vdiv) {
                            val want = offsetNow.value + volts
                            sent = want
                            sendOffset.value(want)
                        }
                        dragVolts = 0.0
                    } else if (!moved && System.currentTimeMillis() - started < holdMs) {
                        val dx = down.position.x - size.width / 2f
                        val dy = down.position.y - size.height / 2f
                        if (kotlin.math.abs(dx) >= kotlin.math.abs(dy))
                            tapTime.value(if (dx < 0f) -1 else 1)
                        else
                            tapVdiv.value(if (dy < 0f) 1 else -1)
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

            for (i in 0..COLUMNS) {
                val x = i * widthPerDiv
                drawLine(
                    if (i == COLUMNS / 2) ScopeColors.GridAxis else ScopeColors.Grid,
                    Offset(x, 0f),
                    Offset(x, height),
                    strokeWidth = if (i == COLUMNS / 2) 1.4f else 1f,
                )
            }
            for (j in 0..ROWS) {
                val y = j * heightPerDiv
                drawLine(
                    if (j == ROWS / 2) ScopeColors.GridAxis else ScopeColors.Grid,
                    Offset(0f, y),
                    Offset(width, y),
                    strokeWidth = if (j == ROWS / 2) 1.4f else 1f,
                )
            }

            frame?.channels?.forEach { trace ->
                if (!trace.available || trace.points < 1) return@forEach
                val color = if (trace.channel == 1) ScopeColors.Channel1 else ScopeColors.Channel2
                val slide = if (trace.channel == selectedChannel) shift else 0.0
                val base = (trace.offset + slide).toFloat()
                val vdiv = if (trace.vdiv > 0.0) trace.vdiv.toFloat() else 0.5f
                val scale = heightPerDiv / vdiv
                val count = trace.points
                val stepX = if (count > 1) width / (count - 1) else width
                val line = Path()
                for (i in 0 until count) {
                    val x = i * stepX
                    val high = height / 2f - (trace.high[i] + base) * scale
                    val low = height / 2f - (trace.low[i] + base) * scale
                    if (high - low > 1.5f) drawLine(color, Offset(x, high), Offset(x, low), strokeWidth = 1.2f)
                    val middle = (high + low) / 2f
                    if (i == 0) line.moveTo(x, middle) else line.lineTo(x, middle)
                }
                drawPath(line, color, style = Stroke(width = 2f))
            }

            if (settings != null) {
                val source = settings.trigger.source
                val trace = frame?.channels?.firstOrNull { it.channel == source }
                val sourceChannel = settings.channels.firstOrNull { it.channel == source }
                val vdiv = (trace?.vdiv ?: sourceChannel?.vdiv ?: 0.5).toFloat()
                if (vdiv > 0f) {
                    val slide = if (settings.trigger.source == selectedChannel) shift else 0.0
                    val offset = ((trace?.offset ?: sourceChannel?.offset ?: 0.0) + slide).toFloat()
                    val y = (height / 2f - (settings.trigger.level.toFloat() + offset) * (heightPerDiv / vdiv))
                        .coerceIn(7f, height - 7f)
                    val color = if (source == 1) ScopeColors.Channel1 else ScopeColors.Channel2
                    val left = Path().apply {
                        moveTo(2f, y - 6f); lineTo(10f, y); lineTo(2f, y + 6f); close()
                    }
                    val right = Path().apply {
                        moveTo(width - 2f, y - 6f); lineTo(width - 10f, y); lineTo(width - 2f, y + 6f); close()
                    }
                    drawPath(left, color)
                    drawPath(right, color)
                }
            }

            if (markers != null) {
                val xa = markers.a.coerceIn(0f, 1f) * width
                val xb = markers.b.coerceIn(0f, 1f) * width
                drawRect(
                    color = ScopeColors.Accent.copy(alpha = 0.07f),
                    topLeft = Offset(minOf(xa, xb), 0f),
                    size = Size(kotlin.math.abs(xb - xa), height),
                )
                val dash = PathEffect.dashPathEffect(floatArrayOf(7f, 6f), 0f)
                drawLine(ScopeColors.Accent, Offset(xa, 0f), Offset(xa, height), 1.2f, pathEffect = dash)
                drawLine(ScopeColors.Accent, Offset(xb, 0f), Offset(xb, height), 1.2f, pathEffect = dash)
                val label = android.graphics.Paint().apply {
                    color = 0xFFC4B5FD.toInt()
                    textSize = 10.sp.toPx()
                    isAntiAlias = true
                }
                drawContext.canvas.nativeCanvas.drawText("A", xa + 3f, 12.sp.toPx(), label)
                drawContext.canvas.nativeCanvas.drawText("B", xb + 3f, 12.sp.toPx(), label)
            }

            drawRect(color = accent.copy(alpha = 0.45f), style = Stroke(width = 2f))
        }

        Column(
            Modifier.align(Alignment.TopEnd).padding(8.dp),
            horizontalAlignment = Alignment.End,
            verticalArrangement = Arrangement.spacedBy(1.dp),
        ) {
            Text("Vpp " + formatValue(values?.get("vpp"), "V"), color = ScopeColors.Text, fontSize = 11.sp, lineHeight = 13.sp, fontFamily = FontFamily.Monospace)
            Text(formatValue(values?.get("frequency"), "Hz"), color = ScopeColors.Text, fontSize = 11.sp, lineHeight = 13.sp, fontFamily = FontFamily.Monospace)
            Text(formatValue(channel?.vdiv, "V"), color = ScopeColors.Text, fontSize = 11.sp, lineHeight = 13.sp, fontWeight = FontWeight.Bold, fontFamily = FontFamily.Monospace)
        }

        if (markers != null) {
            Text(
                "MARKER A/B · ΔT " + formatValue(markerTime, "s"),
                color = ScopeColors.Accent,
                fontSize = 9.sp,
                lineHeight = 11.sp,
                fontFamily = FontFamily.Monospace,
                modifier = Modifier.align(Alignment.BottomStart).padding(horizontal = 8.dp, vertical = 4.dp),
            )
        }

        Text(
            "CH$selectedChannel " + formatValue(channel?.vdiv, "V/div") + " · " + formatValue(settings?.timebase, "s"),
            color = ScopeColors.TextDim,
            fontSize = 9.sp,
            lineHeight = 11.sp,
            fontFamily = FontFamily.Monospace,
            modifier = Modifier.align(Alignment.BottomEnd).padding(horizontal = 8.dp, vertical = 4.dp),
        )
    }
}
