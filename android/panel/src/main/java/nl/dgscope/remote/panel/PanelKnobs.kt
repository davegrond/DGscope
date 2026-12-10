package nl.dgscope.remote.panel

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.gestures.detectVerticalDragGestures
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.drawscope.rotate
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import nl.dgscope.remote.RemoteClient
import nl.dgscope.remote.RemoteState
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.TimeLadder
import nl.dgscope.remote.VdivLadder
import nl.dgscope.remote.ladderStep
import org.json.JSONObject

/** The four knobs. Drag up to step up, down to step down. */
@Composable
fun PanelKnobs(state: RemoteState, client: RemoteClient, selected: Int) {
    val settings = state.settings
    val channel = settings?.channels?.firstOrNull { it.channel == selected }
    val source = settings?.trigger?.source ?: 1
    val sourceChannel = settings?.channels?.firstOrNull { it.channel == source }

    Row(
        Modifier.fillMaxWidth().padding(horizontal = 10.dp, vertical = 4.dp),
        horizontalArrangement = Arrangement.SpaceEvenly,
        verticalAlignment = Alignment.CenterVertically,
    ) {
        PanelKnob("V/DIV", ladderFraction(VdivLadder, channel?.vdiv)) { step ->
            client.command(
                "channel.set",
                JSONObject().put("channel", selected)
                    .put("vdiv", ladderStep(channel?.vdiv ?: 0.5, step, VdivLadder)),
            )
        }
        PanelKnob("POSITIE", levelFraction(channel?.offset, channel?.vdiv)) { step ->
            client.command(
                "channel.set",
                JSONObject().put("channel", selected)
                    .put("offset", (channel?.offset ?: 0.0) + step * (channel?.vdiv ?: 0.5) / 5.0),
            )
        }
        PanelKnob("TIJD", ladderFraction(TimeLadder, settings?.timebase)) { step ->
            if (settings?.running == true)
                client.command(
                    "timebase.set",
                    JSONObject().put("s_div", ladderStep(settings.timebase, step, TimeLadder)),
                )
            else
                state.message = "Press START to change the time/div."
        }
        PanelKnob("TRIGGER", levelFraction(settings?.trigger?.level, sourceChannel?.vdiv ?: 0.5)) { step ->
            client.command(
                "trigger.set",
                JSONObject().put("level", (settings?.trigger?.level ?: 0.0) + step * (sourceChannel?.vdiv ?: 0.5) / 5.0),
            )
        }
    }
}

@Composable
private fun PanelKnob(label: String, fraction: Float, onStep: (Int) -> Unit) {
    val stepPx = with(LocalDensity.current) { 14.dp.toPx() }
    var acc by remember { mutableStateOf(0f) }
    val angle = -135f + 270f * fraction.coerceIn(0f, 1f)

    Column(horizontalAlignment = Alignment.CenterHorizontally) {
        Canvas(
            Modifier
                .size(52.dp)
                .pointerInput(Unit) {
                    detectVerticalDragGestures { change, drag ->
                        change.consume()
                        acc += drag
                        while (acc <= -stepPx) {
                            acc += stepPx
                            onStep(1)
                        }
                        while (acc >= stepPx) {
                            acc -= stepPx
                            onStep(-1)
                        }
                    }
                },
        ) {
            val radius = size.minDimension / 2f
            drawCircle(Color(0xFF11181F), radius = radius)
            drawCircle(Color(0xFF33475A), radius = radius - 1f, style = Stroke(2.dp.toPx()))
            for (tick in 0..10) {
                rotate(-135f + 27f * tick) {
                    drawLine(
                        Color(0xFF4B5D6B),
                        Offset(center.x, 2.dp.toPx()),
                        Offset(center.x, 6.dp.toPx()),
                        strokeWidth = 1.dp.toPx(),
                    )
                }
            }
            drawCircle(
                Brush.radialGradient(
                    listOf(Color(0xFF43535F), Color(0xFF1B252D)),
                    center = center,
                    radius = radius * 0.75f,
                ),
                radius = radius * 0.72f,
            )
            rotate(angle) {
                drawLine(
                    Color(0xFFF0F8FD),
                    Offset(center.x, center.y - radius * 0.62f),
                    Offset(center.x, center.y - radius * 0.22f),
                    strokeWidth = 3.dp.toPx(),
                )
            }
        }
        Text(label, color = ScopeColors.TextDim, fontSize = 8.sp, lineHeight = 10.sp)
    }
}

private fun ladderFraction(ladder: List<Double>, value: Double?): Float {
    if (value == null || ladder.isEmpty()) return 0.5f
    val index = ladder.indices.minByOrNull { kotlin.math.abs(ladder[it] - value) } ?: 0
    return index.toFloat() / (ladder.size - 1).coerceAtLeast(1)
}

private fun levelFraction(level: Double?, vdiv: Double?): Float {
    val span = (vdiv ?: 0.5) * 4.0
    if (span <= 0.0) return 0.5f
    return (((level ?: 0.0) / span) + 1.0).div(2.0).toFloat()
}
