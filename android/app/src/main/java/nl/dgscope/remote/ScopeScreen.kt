package nl.dgscope.remote

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.gestures.detectTapGestures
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
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.hapticfeedback.HapticFeedbackType
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.platform.LocalHapticFeedback
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.delay
import org.json.JSONObject

private const val GRID_COLUMNS = 10
private const val GRID_ROWS = 8

/**
 * The share of each side of the plot that acts as a tap zone. A tap counts
 * for the side it is nearest to, measured as a share of that side, so the
 * left and right bands are as easy to hit as the top and bottom ones.
 */
private const val ZONE = 0.30f

private const val ZONE_NONE = 0
private const val ZONE_LEFT = 1
private const val ZONE_RIGHT = 2
private const val ZONE_TOP = 3
private const val ZONE_BOTTOM = 4

private class MeasureField(val key: String, val label: String, val unit: String)

private val MeasureFields = listOf(
    MeasureField("min", "Vmin", "V"),
    MeasureField("max", "Vmax", "V"),
    MeasureField("vpp", "Vpp", "V"),
    MeasureField("frequency", "Freq", "Hz"),
    MeasureField("period", "Time", "s"),
    MeasureField("duty", "Duty", "%"),
)

private fun channelColor(channel: Int): Color =
    if (channel == 1) ScopeColors.Channel1 else ScopeColors.Channel2

private fun fieldText(values: Map<String, Double>?, field: MeasureField): String {
    val value = values?.get(field.key)
    return if (field.unit == "%") formatPercent(value) else formatValue(value, field.unit)
}

/**
 * The scope face: a black grid, the traces, a thin measurement strip along the
 * bottom, and four tap zones. A tap near an edge steps a value; a tap in the
 * middle opens the full measurement box for a few seconds.
 */
@Composable
fun ScopeScreen(
    state: RemoteState,
    client: RemoteClient,
    selectedChannel: Int,
    modifier: Modifier = Modifier,
    notesOn: Boolean = false,
    onNotesDone: () -> Unit = {},
) {
    val settings = state.settings
    val haptic = LocalHapticFeedback.current
    var boxOpen by remember { mutableStateOf(false) }
    var flash by remember { mutableStateOf(ZONE_NONE) }

    LaunchedEffect(boxOpen) {
        if (boxOpen) {
            delay(6000)
            boxOpen = false
        }
    }
    LaunchedEffect(flash) {
        if (flash != ZONE_NONE) {
            delay(150)
            flash = ZONE_NONE
        }
    }

    val channel = settings?.channels?.firstOrNull { it.channel == selectedChannel }
    val timebase = settings?.timebase ?: 1e-3
    val running = settings?.running == true

    Box(modifier.background(ScopeColors.Background)) {
        ScopePlot(
            state = state,
            selectedChannel = selectedChannel,
            flash = flash,
            onZone = { zone ->
                flash = zone
                haptic.performHapticFeedback(HapticFeedbackType.TextHandleMove)
                when (zone) {
                    // Left is slower, right is faster: the wave widens or
                    // narrows under the finger, in both directions. The meter
                    // takes a new time base only while it runs.
                    ZONE_LEFT -> if (running) client.command(
                        "timebase.set",
                        JSONObject().put("s_div", ladderStep(timebase, 1, TimeLadder)),
                    ) else state.message = "Press START to change the time/div."
                    ZONE_RIGHT -> if (running) client.command(
                        "timebase.set",
                        JSONObject().put("s_div", ladderStep(timebase, -1, TimeLadder)),
                    ) else state.message = "Press START to change the time/div."
                    ZONE_TOP -> client.command(
                        "channel.set",
                        JSONObject().put("channel", selectedChannel)
                            .put("vdiv", ladderStep(channel?.vdiv ?: 0.5, 1, VdivLadder)),
                    )
                    ZONE_BOTTOM -> client.command(
                        "channel.set",
                        JSONObject().put("channel", selectedChannel)
                            .put("vdiv", ladderStep(channel?.vdiv ?: 0.5, -1, VdivLadder)),
                    )
                    else -> boxOpen = !boxOpen
                }
            },
            modifier = Modifier.fillMaxSize(),
        )

        if (notesOn)
            ChalkBoard(onDone = onNotesDone, modifier = Modifier.fillMaxSize())

        if (boxOpen && !notesOn) {
            MeasureBox(
                state,
                Modifier
                    .align(Alignment.BottomStart)
                    .padding(start = 8.dp, bottom = 8.dp),
            )
        } else if (!notesOn) {
            MeasureStrip(
                state = state,
                modifier = Modifier.align(Alignment.BottomStart).fillMaxWidth(),
            )
        }
    }
}

@Composable
fun ScopePlot(
    state: RemoteState,
    selectedChannel: Int,
    flash: Int,
    onZone: (Int) -> Unit,
    modifier: Modifier = Modifier,
) {
    val frame = state.frame
    val settings = state.settings
    // The tap handler must read the newest settings, not the ones from the
    // composition that created it.
    val currentOnZone = rememberUpdatedState(onZone)

    Canvas(
        modifier.pointerInput(Unit) {
            detectTapGestures { offset ->
                val width = size.width.toFloat()
                val height = size.height.toFloat()
                if (width <= 0f || height <= 0f) return@detectTapGestures
                // A share of the side, so a tap one finger from the left edge
                // counts as left on a wide screen too.
                val edges = arrayOf(
                    ZONE_LEFT to offset.x / width,
                    ZONE_RIGHT to (width - offset.x) / width,
                    ZONE_TOP to offset.y / height,
                    ZONE_BOTTOM to (height - offset.y) / height,
                )
                val nearest = edges.minByOrNull { it.second }
                val zone = when {
                    nearest == null || nearest.second > ZONE -> ZONE_NONE
                    else -> nearest.first
                }
                currentOnZone.value(zone)
            }
        },
    ) {
        val width = size.width
        val height = size.height
        if (width <= 0f || height <= 0f) return@Canvas
        val heightPerDiv = height / GRID_ROWS

        for (i in 0..GRID_COLUMNS) {
            val x = i * width / GRID_COLUMNS
            drawLine(
                if (i == GRID_COLUMNS / 2) ScopeColors.GridAxis else ScopeColors.Grid,
                Offset(x, 0f),
                Offset(x, height),
                strokeWidth = 1f,
            )
        }
        for (j in 0..GRID_ROWS) {
            val y = j * height / GRID_ROWS
            drawLine(
                if (j == GRID_ROWS / 2) ScopeColors.GridAxis else ScopeColors.Grid,
                Offset(0f, y),
                Offset(width, y),
                strokeWidth = 1f,
            )
        }
        for (i in 0..GRID_COLUMNS * 5) {
            val x = i * width / (GRID_COLUMNS * 5)
            drawLine(ScopeColors.GridAxis, Offset(x, height / 2f - 3f), Offset(x, height / 2f + 3f))
        }
        for (j in 0..GRID_ROWS * 5) {
            val y = j * height / (GRID_ROWS * 5)
            drawLine(ScopeColors.GridAxis, Offset(width / 2f - 3f, y), Offset(width / 2f + 3f, y))
        }

        frame?.channels?.forEach { trace ->
            if (!trace.available || trace.points < 1) return@forEach
            val color = channelColor(trace.channel)
            val vdiv = if (trace.vdiv > 0.0) trace.vdiv.toFloat() else 0.5f
            val scale = heightPerDiv / vdiv
            val count = trace.points
            val stepX = if (count > 1) width / (count - 1) else width
            val line = Path()
            for (i in 0 until count) {
                val x = i * stepX
                val high = height / 2f - (trace.high[i] + trace.offset.toFloat()) * scale
                val low = height / 2f - (trace.low[i] + trace.offset.toFloat()) * scale
                if (high - low > 1.5f)
                    drawLine(color, Offset(x, high), Offset(x, low), strokeWidth = 1.4f)
                val middle = (high + low) / 2f
                if (i == 0) line.moveTo(x, middle) else line.lineTo(x, middle)
            }
            drawPath(line, color, style = Stroke(width = 2f))
        }

        if (settings != null) {
            val source = settings.trigger.source
            val trace = frame?.channels?.firstOrNull { it.channel == source }
            val channel = settings.channels.firstOrNull { it.channel == source }
            val vdiv = (trace?.vdiv ?: channel?.vdiv ?: 0.5).toFloat()
            if (vdiv > 0f) {
                val offset = (trace?.offset ?: channel?.offset ?: 0.0).toFloat()
                val scale = heightPerDiv / vdiv
                val y = (height / 2f - (settings.trigger.level.toFloat() + offset) * scale)
                    .coerceIn(7f, height - 7f)
                val color = channelColor(source)
                val left = Path().apply {
                    moveTo(2f, y - 6f)
                    lineTo(10f, y)
                    lineTo(2f, y + 6f)
                    close()
                }
                val right = Path().apply {
                    moveTo(width - 2f, y - 6f)
                    lineTo(width - 10f, y)
                    lineTo(width - 2f, y + 6f)
                    close()
                }
                drawPath(left, color)
                drawPath(right, color)
            }
        }

        // A thin edge in the colour of the chosen channel: the top and bottom
        // taps change that channel.
        drawRect(
            color = channelColor(selectedChannel).copy(alpha = 0.45f),
            style = Stroke(width = 2f),
        )

        // The zone that just acted lights up for a moment.
        if (flash != ZONE_NONE) {
            val bandWidth = width * ZONE
            val bandHeight = height * ZONE
            val (topLeft, bandSize) = when (flash) {
                ZONE_LEFT -> Offset(0f, 0f) to Size(bandWidth, height)
                ZONE_RIGHT -> Offset(width - bandWidth, 0f) to Size(bandWidth, height)
                ZONE_TOP -> Offset(0f, 0f) to Size(width, bandHeight)
                else -> Offset(0f, height - bandHeight) to Size(width, bandHeight)
            }
            drawRect(
                color = channelColor(selectedChannel).copy(alpha = 0.12f),
                topLeft = topLeft,
                size = bandSize,
            )
        }
    }
}

/** Two thin lines along the bottom: every value, one channel per line. */
@Composable
private fun MeasureStrip(
    state: RemoteState,
    modifier: Modifier = Modifier,
) {
    Column(
        modifier
            .background(Color(0x99000000))
            .padding(horizontal = 6.dp, vertical = 1.dp),
    ) {
        for (channel in 1..2) {
            val values = state.measures[channel]
            Row(
                Modifier.fillMaxWidth(),
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.spacedBy(4.dp),
            ) {
                Text(
                    "CH$channel",
                    color = channelColor(channel),
                    fontSize = 9.sp,
                    fontWeight = FontWeight.Bold,
                    fontFamily = FontFamily.Monospace,
                    modifier = Modifier.width(26.dp),
                )
                for (field in MeasureFields) {
                    Text(
                        field.label + " " + fieldText(values, field),
                        color = ScopeColors.Text,
                        fontSize = 9.sp,
                        fontFamily = FontFamily.Monospace,
                        maxLines = 1,
                        modifier = Modifier.weight(1f),
                    )
                }
            }
        }
    }
}

/** The full box, shown on a tap in the middle of the plot. */
@Composable
private fun MeasureBox(state: RemoteState, modifier: Modifier = Modifier) {
    Row(
        modifier
            .clip(RoundedCornerShape(4.dp))
            .background(Color(0xE6000000))
            .border(1.dp, ScopeColors.PanelEdge, RoundedCornerShape(4.dp))
            .padding(horizontal = 8.dp, vertical = 5.dp),
        horizontalArrangement = Arrangement.spacedBy(16.dp),
    ) {
        for (channel in 1..2) {
            MeasureColumn(channel, state.measures[channel])
        }
    }
}

@Composable
private fun MeasureColumn(channel: Int, values: Map<String, Double>?) {
    Column(Modifier.width(132.dp), verticalArrangement = Arrangement.spacedBy(1.dp)) {
        Text(
            "CH$channel",
            color = channelColor(channel),
            fontSize = 10.sp,
            fontWeight = FontWeight.Bold,
            fontFamily = FontFamily.Monospace,
        )
        for (field in MeasureFields) {
            Row(Modifier.width(132.dp), horizontalArrangement = Arrangement.SpaceBetween) {
                Text(field.label, color = ScopeColors.TextDim, fontSize = 9.sp)
                Text(
                    fieldText(values, field),
                    color = ScopeColors.Text,
                    fontSize = 9.sp,
                    fontFamily = FontFamily.Monospace,
                )
            }
        }
    }
}
