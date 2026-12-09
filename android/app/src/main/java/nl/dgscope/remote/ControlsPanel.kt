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

/**
 * The control column: time base, both channels and the trigger. Every button
 * writes through the client, which holds the write lease. The run and mode
 * buttons live in the top bar, so this column fits without scrolling.
 */
@Composable
fun ControlsPanel(
    state: RemoteState,
    client: RemoteClient,
    selected: Int,
    onSelect: (Int) -> Unit,
    modifier: Modifier = Modifier,
) {
    val settings = state.settings
    val trigger = settings?.trigger
    val channel = settings?.channels?.firstOrNull { it.channel == selected }
    val sourceChannel = settings?.channels?.firstOrNull { it.channel == trigger?.source }

    Column(
        modifier.verticalScroll(rememberScrollState()),
        verticalArrangement = Arrangement.spacedBy(3.dp),
    ) {
        SectionBar("HORIZONTAAL")
        StepperRow(
            label = formatTime(settings?.timebase),
            onDown = {
                client.command(
                    "timebase.set",
                    JSONObject().put("s_div", ladderStep(settings?.timebase ?: 1e-3, -1, TimeLadder)),
                )
            },
            onUp = {
                client.command(
                    "timebase.set",
                    JSONObject().put("s_div", ladderStep(settings?.timebase ?: 1e-3, 1, TimeLadder)),
                )
            },
        )

        SectionBar("VERTICAAL")
        Row(horizontalArrangement = Arrangement.spacedBy(5.dp)) {
            for (number in 1..2) {
                Chip(
                    "CH$number",
                    selected = selected == number,
                    color = if (number == 1) ScopeColors.Channel1 else ScopeColors.Channel2,
                    modifier = Modifier.weight(1f),
                ) { onSelect(number) }
            }
        }
        StepperRow(
            label = formatValue(channel?.vdiv, "V/div"),
            onDown = {
                client.command(
                    "channel.set",
                    JSONObject().put("channel", selected)
                        .put("vdiv", ladderStep(channel?.vdiv ?: 0.5, -1, VdivLadder)),
                )
            },
            onUp = {
                client.command(
                    "channel.set",
                    JSONObject().put("channel", selected)
                        .put("vdiv", ladderStep(channel?.vdiv ?: 0.5, 1, VdivLadder)),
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

        SectionBar("TRIGGER")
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

/** A short bar and a small label: less height than a heading. */
@Composable
private fun SectionBar(text: String) {
    Row(
        Modifier.padding(top = 3.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Box(Modifier.width(14.dp).height(2.dp).background(ScopeColors.PanelEdge))
        Text(
            text,
            color = ScopeColors.TextDim,
            fontSize = 8.sp,
            fontWeight = FontWeight.Bold,
            modifier = Modifier.padding(start = 5.dp),
        )
    }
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
                .padding(vertical = 5.dp),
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
