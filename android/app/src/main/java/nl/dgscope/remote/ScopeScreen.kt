package nl.dgscope.remote

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.unit.dp
import kotlin.math.min

private val GridColor = Color(0xFF22314A)
private val Channel1Color = Color(0xFFFACC15)
private val Channel2Color = Color(0xFF38BDF8)
private const val GRID_COLUMNS = 10
private const val GRID_ROWS = 8

@Composable
fun ScopeScreen(state: RemoteState, modifier: Modifier = Modifier) {
    val settings = state.settings
    val frame = state.frame
    val channel1 = settings?.channels?.firstOrNull { it.channel == 1 }
    val channel2 = settings?.channels?.firstOrNull { it.channel == 2 }

    Column(modifier.fillMaxSize()) {
        Row(
            Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceBetween,
        ) {
            Text("CH1 " + formatValue(channel1?.vdiv, "V/div"), style = MaterialTheme.typography.labelMedium)
            Text("CH2 " + formatValue(channel2?.vdiv, "V/div"), style = MaterialTheme.typography.labelMedium)
            // The settings carry the live run state; a stopped pump sends no
            // new frames, so the last frame keeps its old flag.
            Text(
                if (settings?.running ?: (frame?.running ?: false)) "loopt" else "gestopt",
                style = MaterialTheme.typography.labelMedium,
            )
            Text(formatTime(settings?.timebase), style = MaterialTheme.typography.labelMedium)
        }

        ScopePlot(frame, Modifier.fillMaxWidth().weight(1f).padding(vertical = 8.dp))

        ReadoutRow(1, state.measures[1])
        ReadoutRow(2, state.measures[2])
    }
}

@Composable
private fun ReadoutRow(channel: Int, values: Map<String, Double>?) {
    val v = values.orEmpty()
    Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceEvenly) {
        Readout("CH$channel Vpp", formatValue(v["vpp"], "V"))
        Readout("Vrms", formatValue(v["vrms"], "V"))
        Readout("Freq", formatValue(v["frequency"], "Hz"))
        Readout("Periode", formatValue(v["period"], "s"))
    }
}

@Composable
private fun Readout(label: String, value: String) {
    Column(horizontalAlignment = Alignment.CenterHorizontally) {
        Text(value, style = MaterialTheme.typography.bodyMedium)
        Text(label, style = MaterialTheme.typography.labelSmall, color = MaterialTheme.colorScheme.outline)
    }
}

/**
 * Draws the newest frame: one filled band per channel from the min/max pairs,
 * 8 divisions high and 10 wide, like the desktop grid.
 */
@Composable
fun ScopePlot(frame: Frame?, modifier: Modifier = Modifier) {
    Canvas(modifier) {
        val width = size.width
        val height = size.height
        if (width <= 0f || height <= 0f) return@Canvas

        for (i in 1 until GRID_COLUMNS) {
            val x = i * width / GRID_COLUMNS
            drawLine(GridColor, Offset(x, 0f), Offset(x, height), strokeWidth = 1f)
        }
        for (i in 1 until GRID_ROWS) {
            val y = i * height / GRID_ROWS
            drawLine(GridColor, Offset(0f, y), Offset(width, y), strokeWidth = 1f)
        }

        frame?.channels?.forEach { trace ->
            if (!trace.available) return@forEach
            val count = min(trace.low.size, trace.high.size)
            if (count < 2) return@forEach
            val vdiv = if (trace.vdiv > 0.0) trace.vdiv else 0.5
            val scale = (height / GRID_ROWS).toFloat() / vdiv.toFloat()
            val path = Path()
            for (i in 0 until count) {
                val x = i * width / (count - 1)
                val y = height / 2f - (trace.high[i] + trace.offset.toFloat()) * scale
                if (i == 0) path.moveTo(x, y) else path.lineTo(x, y)
            }
            for (i in count - 1 downTo 0) {
                val x = i * width / (count - 1)
                val y = height / 2f - (trace.low[i] + trace.offset.toFloat()) * scale
                path.lineTo(x, y)
            }
            drawPath(
                path,
                if (trace.channel == 1) Channel1Color else Channel2Color,
                style = Stroke(width = 1.6f),
            )
        }
    }
}
