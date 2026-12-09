package nl.dgscope.remote

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp

private const val GRID_COLUMNS = 10
private const val GRID_ROWS = 8

/** The scope face: a black grid, the traces, and the measurement box. */
@Composable
fun ScopeScreen(state: RemoteState, modifier: Modifier = Modifier) {
    Box(modifier.background(ScopeColors.Background)) {
        ScopePlot(state, Modifier.fillMaxSize())
        MeasureBox(
            state,
            Modifier
                .align(Alignment.BottomStart)
                .padding(start = 8.dp, bottom = 8.dp),
        )
    }
}

@Composable
fun ScopePlot(state: RemoteState, modifier: Modifier = Modifier) {
    val frame = state.frame
    val settings = state.settings

    Canvas(modifier) {
        val width = size.width
        val height = size.height
        if (width <= 0f || height <= 0f) return@Canvas
        val heightPerDiv = height / GRID_ROWS

        // Grid, with brighter centre lines like the meter.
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
        // Small ticks along the centre lines, every fifth of a division.
        for (i in 0..GRID_COLUMNS * 5) {
            val x = i * width / (GRID_COLUMNS * 5)
            drawLine(ScopeColors.GridAxis, Offset(x, height / 2f - 3f), Offset(x, height / 2f + 3f))
        }
        for (j in 0..GRID_ROWS * 5) {
            val y = j * height / (GRID_ROWS * 5)
            drawLine(ScopeColors.GridAxis, Offset(width / 2f - 3f, y), Offset(width / 2f + 3f, y))
        }

        // A line through the middle of every column keeps the trace whole,
        // and a segment per column shows the min/max spread of that column.
        frame?.channels?.forEach { trace ->
            if (!trace.available || trace.points < 1) return@forEach
            val color = if (trace.channel == 1) ScopeColors.Channel1 else ScopeColors.Channel2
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

        // Trigger markers: a small arrow on both edges at the trigger level.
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
                val color = if (source == 1) ScopeColors.Channel1 else ScopeColors.Channel2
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
    }
}

/** The measurement box: min, max, Vpp, frequency, period and duty per channel. */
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
            color = if (channel == 1) ScopeColors.Channel1 else ScopeColors.Channel2,
            fontSize = 10.sp,
            fontWeight = FontWeight.Bold,
            fontFamily = FontFamily.Monospace,
        )
        MeasureLine("Vmin", formatValue(values?.get("min"), "V"))
        MeasureLine("Vmax", formatValue(values?.get("max"), "V"))
        MeasureLine("Vpp", formatValue(values?.get("vpp"), "V"))
        MeasureLine("Freq", formatValue(values?.get("frequency"), "Hz"))
        MeasureLine("Tijd", formatValue(values?.get("period"), "s"))
        MeasureLine("Duty", formatPercent(values?.get("duty")))
    }
}

@Composable
private fun MeasureLine(label: String, value: String) {
    Row(Modifier.width(132.dp), horizontalArrangement = Arrangement.SpaceBetween) {
        Text(label, color = ScopeColors.TextDim, fontSize = 9.sp)
        Text(
            value,
            color = ScopeColors.Text,
            fontSize = 9.sp,
            fontFamily = FontFamily.Monospace,
        )
    }
}
