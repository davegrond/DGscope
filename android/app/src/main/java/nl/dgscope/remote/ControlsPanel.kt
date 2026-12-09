package nl.dgscope.remote

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.gestures.detectTapGestures
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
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
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.hapticfeedback.HapticFeedbackType
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.platform.LocalHapticFeedback
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.delay
import org.json.JSONObject
import kotlin.math.abs
import kotlin.math.ln

private val VdivLadder = listOf(
    0.001, 0.002, 0.005, 0.01, 0.02, 0.05, 0.1, 0.2, 0.5, 1.0, 2.0, 5.0, 10.0,
)
private val TimeLadder = listOf(
    10e-9, 20e-9, 50e-9, 100e-9, 200e-9, 500e-9,
    1e-6, 2e-6, 5e-6, 10e-6, 20e-6, 50e-6,
    100e-6, 200e-6, 500e-6,
    1e-3, 2e-3, 5e-3, 10e-3, 20e-3, 50e-3,
    100e-3, 200e-3, 500e-3,
    1.0, 2.0, 5.0, 10.0, 20.0,
)

/** Steps to the next value on the ladder near [current]. */
private fun step(current: Double, direction: Int, ladder: List<Double>): Double {
    if (ladder.isEmpty()) return current
    if (current <= 0.0) return ladder.first()
    var index = 0
    var best = Double.MAX_VALUE
    ladder.forEachIndexed { i, value ->
        val distance = abs(ln(value / current))
        if (distance < best) {
            best = distance
            index = i
        }
    }
    return ladder[(index + direction).coerceIn(0, ladder.lastIndex)]
}

/**
 * The control column: run and stop, time base, both channels and the trigger.
 * Every button writes through the client, which holds the write lease.
 */
@Composable
fun ControlsPanel(state: RemoteState, client: RemoteClient, modifier: Modifier = Modifier) {
    val settings = state.settings
    val running = settings?.running == true
    val trigger = settings?.trigger
    var selected by remember { mutableStateOf(1) }

    val channel = settings?.channels?.firstOrNull { it.channel == selected }
    val sourceChannel = settings?.channels?.firstOrNull { it.channel == trigger?.source }

    Column(
        modifier.verticalScroll(rememberScrollState()),
        verticalArrangement = Arrangement.spacedBy(3.dp),
    ) {
        Row(horizontalArrangement = Arrangement.spacedBy(5.dp)) {
            PanelButton(
                if (running) "STOP" else "RUN",
                modifier = Modifier.weight(1f),
                active = running,
                activeColor = if (running) ScopeColors.Warning else ScopeColors.Run,
            ) { client.command(if (running) "stop" else "run") }
            PanelButton("SINGLE", Modifier.weight(1f)) { client.command("single") }
            PanelButton("AUTO", Modifier.weight(1f)) { client.command("autoscale") }
            PanelButton("MID", Modifier.weight(1f)) { client.command("center") }
        }

        SectionTitle("Horizontal")
        StepperRow(
            label = formatTime(settings?.timebase),
            onDown = {
                client.command(
                    "timebase.set",
                    JSONObject().put("s_div", step(settings?.timebase ?: 1e-3, -1, TimeLadder)),
                )
            },
            onUp = {
                client.command(
                    "timebase.set",
                    JSONObject().put("s_div", step(settings?.timebase ?: 1e-3, 1, TimeLadder)),
                )
            },
        )

        SectionTitle("Vertical")
        Row(horizontalArrangement = Arrangement.spacedBy(5.dp)) {
            for (number in 1..2) {
                Chip(
                    "CH$number",
                    selected = selected == number,
                    color = if (number == 1) ScopeColors.Channel1 else ScopeColors.Channel2,
                    modifier = Modifier.weight(1f),
                ) { selected = number }
            }
        }
        StepperRow(
            label = formatValue(channel?.vdiv, "V/div"),
            onDown = {
                client.command(
                    "channel.set",
                    JSONObject().put("channel", selected)
                        .put("vdiv", step(channel?.vdiv ?: 0.5, -1, VdivLadder)),
                )
            },
            onUp = {
                client.command(
                    "channel.set",
                    JSONObject().put("channel", selected)
                        .put("vdiv", step(channel?.vdiv ?: 0.5, 1, VdivLadder)),
                )
            },
        )
        StepperRow(
            label = formatValue(channel?.offset, "V"),
            onDown = {
                client.command(
                    "channel.set",
                    JSONObject().put("channel", selected)
                        .put("offset", (channel?.offset ?: 0.0) - (channel?.vdiv ?: 0.5) / 5.0),
                )
            },
            onUp = {
                client.command(
                    "channel.set",
                    JSONObject().put("channel", selected)
                        .put("offset", (channel?.offset ?: 0.0) + (channel?.vdiv ?: 0.5) / 5.0),
                )
            },
        )

        SectionTitle("Trigger")
        Row(horizontalArrangement = Arrangement.spacedBy(5.dp)) {
            for (number in 1..2) {
                Chip(
                    "CH$number",
                    selected = trigger?.source == number,
                    color = if (number == 1) ScopeColors.Channel1 else ScopeColors.Channel2,
                    modifier = Modifier.weight(1f),
                ) { client.command("trigger.set", JSONObject().put("source", number)) }
            }
        }
        Row(horizontalArrangement = Arrangement.spacedBy(5.dp)) {
            for (sweep in listOf("auto", "normal", "single")) {
                Chip(
                    formatSweep(sweep),
                    selected = trigger?.sweep == sweep,
                    modifier = Modifier.weight(1f),
                ) { client.command("trigger.set", JSONObject().put("sweep", sweep)) }
            }
        }
        // Level and slope share one row, so the whole column fits on screen.
        Row(
            Modifier.fillMaxWidth(),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(4.dp),
        ) {
            StepButton(
                "−",
                {
                    client.command(
                        "trigger.set",
                        JSONObject().put(
                            "level",
                            (trigger?.level ?: 0.0) - triggerStep(sourceChannel),
                        ),
                    )
                },
                Modifier.width(44.dp),
            )
            Text(
                formatValue(trigger?.level, "V"),
                color = ScopeColors.Text,
                fontSize = 11.sp,
                fontFamily = FontFamily.Monospace,
                textAlign = TextAlign.Center,
                maxLines = 1,
                modifier = Modifier
                    .weight(1f)
                    .clip(RoundedCornerShape(4.dp))
                    .background(ScopeColors.Button)
                    .border(1.dp, ScopeColors.ButtonEdge, RoundedCornerShape(4.dp))
                    .padding(vertical = 5.dp),
            )
            StepButton(
                "+",
                {
                    client.command(
                        "trigger.set",
                        JSONObject().put(
                            "level",
                            (trigger?.level ?: 0.0) + triggerStep(sourceChannel),
                        ),
                    )
                },
                Modifier.width(44.dp),
            )
            Chip(
                if (trigger?.slope == "falling") "↘" else "↗",
                selected = false,
                modifier = Modifier.width(44.dp),
            ) {
                client.command(
                    "trigger.set",
                    JSONObject().put(
                        "slope",
                        if (trigger?.slope == "falling") "rising" else "falling",
                    ),
                )
            }
        }
    }
}

private fun triggerStep(channel: ChannelSettings?): Double =
    ((channel?.vdiv ?: 0.5) / 5.0).coerceAtLeast(0.001)

@Composable
private fun SectionTitle(text: String) {
    Text(
        text.uppercase(),
        color = ScopeColors.TextDim,
        fontSize = 9.sp,
        fontWeight = FontWeight.Bold,
        modifier = Modifier.padding(top = 2.dp),
    )
}

@Composable
private fun StepperRow(label: String, onDown: () -> Unit, onUp: () -> Unit) {
    Row(
        Modifier.fillMaxWidth(),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(4.dp),
    ) {
        StepButton("−", onDown, Modifier.width(44.dp))
        Text(
            label,
            color = ScopeColors.Text,
            fontSize = 11.sp,
            fontFamily = FontFamily.Monospace,
            textAlign = TextAlign.Center,
            maxLines = 1,
            modifier = Modifier
                .weight(1f)
                .clip(RoundedCornerShape(4.dp))
                .background(ScopeColors.Button)
                .border(1.dp, ScopeColors.ButtonEdge, RoundedCornerShape(4.dp))
                .padding(vertical = 7.dp),
        )
        StepButton("+", onUp, Modifier.width(44.dp))
    }
}

/** A button that repeats while it is held, with a short tick of feedback. */
@Composable
private fun StepButton(text: String, onStep: () -> Unit, modifier: Modifier = Modifier) {
    val haptic = LocalHapticFeedback.current
    val current = rememberUpdatedState(onStep)
    var held by remember { mutableStateOf(false) }

    LaunchedEffect(held) {
        if (!held)
            return@LaunchedEffect
        delay(450)
        while (true) {
            current.value()
            delay(140)
        }
    }

    Box(
        modifier
            .height(26.dp)
            .clip(RoundedCornerShape(4.dp))
            .background(ScopeColors.Button)
            .border(1.dp, ScopeColors.ButtonEdge, RoundedCornerShape(4.dp))
            .pointerInput(Unit) {
                detectTapGestures(
                    onPress = {
                        held = true
                        current.value()
                        haptic.performHapticFeedback(HapticFeedbackType.TextHandleMove)
                        tryAwaitRelease()
                        held = false
                    },
                )
            },
        contentAlignment = Alignment.Center,
    ) {
        Text(text, color = ScopeColors.Text, fontSize = 15.sp, fontWeight = FontWeight.Bold)
    }
}

@Composable
private fun PanelButton(
    text: String,
    modifier: Modifier = Modifier,
    active: Boolean = false,
    activeColor: Color = ScopeColors.Active,
    onClick: () -> Unit,
) {
    Box(
        modifier
            .height(26.dp)
            .clip(RoundedCornerShape(4.dp))
            .background(if (active) activeColor else ScopeColors.Button)
            .border(1.dp, ScopeColors.ButtonEdge, RoundedCornerShape(4.dp))
            .clickable(onClick = onClick),
        contentAlignment = Alignment.Center,
    ) {
        Text(
            text,
            color = if (active) ScopeColors.ActiveText else ScopeColors.Text,
            fontSize = 11.sp,
            fontWeight = FontWeight.Bold,
        )
    }
}

@Composable
private fun Chip(
    text: String,
    selected: Boolean,
    modifier: Modifier = Modifier,
    color: Color = ScopeColors.Active,
    onClick: () -> Unit,
) {
    Box(
        modifier
            .height(22.dp)
            .clip(RoundedCornerShape(4.dp))
            .background(if (selected) color else ScopeColors.Button)
            .border(1.dp, ScopeColors.ButtonEdge, RoundedCornerShape(4.dp))
            .clickable(onClick = onClick),
        contentAlignment = Alignment.Center,
    ) {
        Text(
            text,
            color = if (selected) ScopeColors.ActiveText else ScopeColors.Text,
            fontSize = 10.sp,
            fontWeight = FontWeight.Bold,
        )
    }
}
