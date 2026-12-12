package nl.dgscope.remote.panel

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.gestures.awaitEachGesture
import androidx.compose.foundation.gestures.awaitFirstDown
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.drawscope.rotate
import androidx.compose.ui.hapticfeedback.HapticFeedbackType
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.platform.LocalHapticFeedback
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import nl.dgscope.remote.RemoteState
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.ScopeCommands
import nl.dgscope.remote.TimeLadder
import nl.dgscope.remote.VdivLadder
import org.json.JSONObject

/**
 * The four knobs. A tap on the left half steps one place down and a tap on the
 * right half steps one place up; a drag up or down steps again each time the
 * finger travels a short way, so a slow knob is now quick to turn and the whole
 * label area answers, not only the middle of the cap. The pointer carries the
 * colour of what it changes: pink for V/div, yellow for CH1, blue for CH2,
 * white for the time base and orange for the trigger.
 */
@Composable
fun PanelKnobs(
    state: RemoteState,
    commands: ScopeCommands,
    selected: Int,
    onVdiv: (Int) -> Unit,
    onTime: (Int) -> Unit,
) {
    val settings = state.settings
    val channel = settings?.channels?.firstOrNull { it.channel == selected }
    val source = settings?.trigger?.source ?: 1
    val sourceChannel = settings?.channels?.firstOrNull { it.channel == source }
    val channelColor = if (selected == 1) ScopeColors.Channel1 else ScopeColors.Channel2

    Row(
        Modifier.fillMaxWidth().padding(horizontal = 20.dp, vertical = 4.dp),
        horizontalArrangement = Arrangement.SpaceBetween,
        verticalAlignment = Alignment.CenterVertically,
    ) {
        PanelKnob("V/DIV", ladderFraction(VdivLadder, channel?.vdiv), ScopeColors.Vdiv, onVdiv)
        PanelKnob("POSITION", levelFraction(channel?.offset, channel?.vdiv), channelColor) { step ->
            commands.command(
                "channel.set",
                JSONObject().put("channel", selected)
                    .put("offset", (channel?.offset ?: 0.0) + step * (channel?.vdiv ?: 0.5) / 5.0),
            )
        }
        PanelKnob("TIME", ladderFraction(TimeLadder, settings?.timebase), ScopeColors.Time, onTime)
        PanelKnob("TRIGGER", levelFraction(settings?.trigger?.level, sourceChannel?.vdiv ?: 0.5), ScopeColors.Trigger) { step ->
            commands.command(
                "trigger.set",
                JSONObject().put("level", (settings?.trigger?.level ?: 0.0) + step * (sourceChannel?.vdiv ?: 0.5) / 5.0),
            )
        }
    }
}

@Composable
private fun PanelKnob(label: String, fraction: Float, accent: Color, onStep: (Int) -> Unit) {
    val haptic = LocalHapticFeedback.current
    val current = rememberUpdatedState(onStep)
    val angle = -135f + 270f * fraction.coerceIn(0f, 1f)

    fun step(direction: Int) {
        haptic.performHapticFeedback(HapticFeedbackType.TextHandleMove)
        current.value(direction)
    }

    Column(
        Modifier
            .width(78.dp)
            .pointerInput(Unit) {
                val stepPx = 12.dp.toPx()
                awaitEachGesture {
                    val down = awaitFirstDown()
                    val start = down.position
                    var pulled = 0f
                    var dragged = false
                    while (true) {
                        val event = awaitPointerEvent()
                        val change = event.changes.firstOrNull { it.id == down.id } ?: break
                        if (!change.pressed) {
                            change.consume()
                            if (!dragged) {
                                if (start.x < size.width / 2f) step(-1) else step(1)
                            }
                            break
                        }
                        if (!dragged && (change.position - start).getDistance() > viewConfiguration.touchSlop)
                            dragged = true
                        if (dragged) {
                            pulled -= change.position.y - change.previousPosition.y
                            while (pulled >= stepPx) {
                                pulled -= stepPx
                                step(1)
                            }
                            while (pulled <= -stepPx) {
                                pulled += stepPx
                                step(-1)
                            }
                            change.consume()
                        }
                    }
                }
            },
        horizontalAlignment = Alignment.CenterHorizontally,
    ) {
        Canvas(Modifier.size(64.dp)) {
            val radius = size.minDimension / 2f
            drawCircle(ScopeColors.Key, radius = radius)
            drawCircle(ScopeColors.KeyEdge, radius = radius - 1f, style = Stroke(2.dp.toPx()))
            for (tick in 0..10) {
                rotate(-135f + 27f * tick) {
                    drawLine(
                        ScopeColors.TextDim.copy(alpha = 0.55f),
                        Offset(center.x, 2.dp.toPx()),
                        Offset(center.x, 7.dp.toPx()),
                        strokeWidth = 1.dp.toPx(),
                    )
                }
            }
            drawCircle(
                Brush.radialGradient(
                    listOf(ScopeColors.KeyEdge, ScopeColors.Key),
                    center = center,
                    radius = radius * 0.75f,
                ),
                radius = radius * 0.72f,
            )
            rotate(angle) {
                drawLine(
                    accent,
                    Offset(center.x, center.y - radius * 0.62f),
                    Offset(center.x, center.y - radius * 0.22f),
                    strokeWidth = 3.dp.toPx(),
                )
            }
        }
        // The gap sits between the knob and the label, not in the line under
        // the text, so the label moves away from the knob.
        Spacer(Modifier.height(2.dp))
        Text(label, color = ScopeColors.TextDim, fontSize = 10.sp, lineHeight = 10.sp)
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
