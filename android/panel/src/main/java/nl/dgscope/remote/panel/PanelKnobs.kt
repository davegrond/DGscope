package nl.dgscope.remote.panel

import nl.dgscope.remote.panelText
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.Image
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.gestures.awaitEachGesture
import androidx.compose.foundation.gestures.awaitFirstDown
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.RowScope
import androidx.compose.foundation.layout.fillMaxHeight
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
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.alpha
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.shadow
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.drawscope.rotate
import androidx.compose.ui.graphics.lerp
import androidx.compose.ui.hapticfeedback.HapticFeedbackType
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.platform.LocalHapticFeedback
import androidx.compose.ui.res.painterResource
import androidx.compose.ui.semantics.CustomAccessibilityAction
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.customActions
import androidx.compose.ui.semantics.disabled
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.semantics.stateDescription
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import nl.dgscope.remote.RemoteState
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.ScopeCommands
import nl.dgscope.remote.TimeLadder
import nl.dgscope.remote.VdivLadder
import nl.dgscope.remote.formatDivisions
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
        Modifier.fillMaxWidth().height(PanelDialsHeight).panelBezel(9.dp, recessed = true)
            .padding(horizontal = 3.dp, vertical = 2.dp),
        horizontalArrangement = Arrangement.spacedBy(4.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        PanelKnob("V/DIV", compactPanelReading(channel?.vdiv, "V"),
            ladderFraction(VdivLadder, channel?.vdiv), ScopeColors.Vdiv, onStep = onVdiv)
        val divisions = channel?.takeIf { it.vdiv > 0.0 }?.let { it.offset / it.vdiv }
        PanelKnob("POSITION", formatDivisions(divisions), levelFraction(channel?.offset, channel?.vdiv), channelColor) { step ->
            commands.command(
                "channel.set",
                JSONObject().put("channel", selected)
                    .put("offset", (channel?.offset ?: 0.0) + step * (channel?.vdiv ?: 0.5) / 5.0),
            )
        }
        PanelKnob("TIME/DIV", compactPanelReading(settings?.timebase, "s"),
            ladderFraction(TimeLadder, settings?.timebase), ScopeColors.Time, onStep = onTime)
        PanelKnob("TRIGGER", compactPanelReading(settings?.trigger?.level, "V"),
            levelFraction(settings?.trigger?.level, sourceChannel?.vdiv ?: 0.5), ScopeColors.Trigger) { step ->
            commands.command(
                "trigger.set",
                JSONObject().put("level", (settings?.trigger?.level ?: 0.0) + step * (sourceChannel?.vdiv ?: 0.5) / 5.0),
            )
        }
    }
}

@Composable
internal fun RowScope.PanelKnob(
    label: String, value: String, fraction: Float, accent: Color,
    enabled: Boolean = true, onStep: (Int) -> Unit,
) {
    val haptic = LocalHapticFeedback.current
    val current = rememberUpdatedState(onStep)
    val angle = -135f + 270f * fraction.coerceIn(0f, 1f)

    fun step(direction: Int) {
        haptic.performHapticFeedback(HapticFeedbackType.TextHandleMove)
        current.value(direction)
    }

    Column(
        Modifier
            .weight(1f)
            .fillMaxHeight()
            .then(if (enabled) Modifier else Modifier.alpha(0.44f))
            .semantics(mergeDescendants = true) {
                contentDescription = label
                stateDescription = value
                if (!enabled) disabled() else customActions = listOf(
                    CustomAccessibilityAction("Decrease") { step(-1); true },
                    CustomAccessibilityAction("Increase") { step(1); true },
                )
            }
            .pointerInput(enabled) {
                if (!enabled) return@pointerInput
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
        verticalArrangement = Arrangement.spacedBy(1.dp, Alignment.CenterVertically),
    ) {
        Box(Modifier.size(68.dp, 60.dp)) {
            if (ScopeColors.light) {
                val metal = ScopeColors.Panel
                Canvas(Modifier.fillMaxSize()) {
                    val pivot = Offset(center.x, 32.dp.toPx())
                    val white = Color.White
                    val edge = ScopeColors.TextDim
                    val radius = 24.dp.toPx()
                    fun finish(a: Color, b: Color, c: Color, d: Color) = Brush.verticalGradient(
                        listOf(a, b, c, d), pivot.y - radius, pivot.y + radius,
                    )
                    drawCircle(edge.copy(alpha = 0.22f), radius, pivot + Offset(0f, 2.dp.toPx()))
                    drawCircle(finish(white, edge, metal, edge), radius, pivot)
                    for (i in 0 until 48) {
                        rotate(i * 7.5f, pivot) {
                            drawLine(edge.copy(alpha = 0.65f), pivot - Offset(0f, radius),
                                pivot - Offset(0f, radius - 2.dp.toPx()), 0.8.dp.toPx())
                        }
                    }
                    drawCircle(edge, 22.dp.toPx(), pivot)
                    drawCircle(finish(white, metal, lerp(metal, edge, 0.27f), white), 21.dp.toPx(), pivot)
                }
            } else Image(
                painterResource(R.drawable.dial_cap), contentDescription = null,
                modifier = Modifier.align(Alignment.TopCenter).padding(top = 6.dp)
                    .size(50.dp, 52.dp).shadow(3.dp, CircleShape, clip = false),
            )
            Canvas(Modifier.fillMaxSize()) {
                val pivot = Offset(center.x, 32.dp.toPx())
                for (tick in 0..10) {
                    val major = tick % 5 == 0
                    rotate(-135f + 27f * tick, pivot) {
                        drawLine(
                            ScopeColors.TextDim.copy(alpha = if (major) 0.92f else 0.65f),
                            Offset(pivot.x, pivot.y - 26.dp.toPx()),
                            Offset(pivot.x, pivot.y - (if (major) 31.dp else 29.dp).toPx()),
                            strokeWidth = (if (major) 1.1.dp else 0.8.dp).toPx(),
                        )
                    }
                }
                rotate(angle, pivot) {
                    val start = Offset(pivot.x, pivot.y - 21.dp.toPx())
                    val end = Offset(pivot.x, pivot.y - 9.dp.toPx())
                    drawLine(accent.copy(alpha = 0.24f), start, end, 4.dp.toPx(), cap = StrokeCap.Round)
                    drawLine(
                        accent, start, end, strokeWidth = 2.35.dp.toPx(), cap = StrokeCap.Round,
                    )
                }
            }
        }
        Text(panelText(label), color = ScopeColors.Text, fontSize = 8.7.sp, lineHeight = 10.sp,
            fontWeight = FontWeight.Bold, letterSpacing = 0.9.sp, maxLines = 1, softWrap = false)
        val shape = RoundedCornerShape(4.dp)
        Box(
            Modifier.width(65.dp).height(18.dp).clip(shape)
                .background(Brush.verticalGradient(listOf(
                    ScopeColors.Background, lerp(ScopeColors.Background, ScopeColors.Panel, 0.36f),
                )))
                .border(1.dp, ScopeColors.PanelEdge, shape),
            contentAlignment = Alignment.Center,
        ) {
            SegmentValue(value, ScopeColors.Led, figureSize = 15.sp, unitSize = 8.5.sp)
        }
    }
}

internal fun ladderFraction(ladder: List<Double>, value: Double?): Float {
    if (value == null || ladder.isEmpty()) return 0.5f
    val index = ladder.indices.minByOrNull { kotlin.math.abs(ladder[it] - value) } ?: 0
    return index.toFloat() / (ladder.size - 1).coerceAtLeast(1)
}

private fun levelFraction(level: Double?, vdiv: Double?): Float {
    val span = (vdiv ?: 0.5) * 4.0
    if (span <= 0.0) return 0.5f
    return (((level ?: 0.0) / span) + 1.0).div(2.0).toFloat()
}
