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
        // One pixel above and one below every row: the column fits a phone
        // screen without scrolling.
        verticalArrangement = Arrangement.spacedBy(1.dp),
    ) {
        SectionBar("TIME/DIV")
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

        SectionBar("VERTICAL")
        Row(horizontalArrangement = Arrangement.spacedBy(5.dp)) {
            for (number in 1..2) {
                SelectKey(
                    "CH$number",
                    selected == number,
                    modifier = Modifier.weight(1f),
                    color = if (number == 1) ScopeColors.Channel1 else ScopeColors.Channel2,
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
                SelectKey(
                    "CH$number",
                    trigger?.source == number,
                    modifier = Modifier.weight(1f),
                    color = if (number == 1) ScopeColors.Channel1 else ScopeColors.Channel2,
                ) { client.command("trigger.set", JSONObject().put("source", number)) }
            }
        }
        Row(horizontalArrangement = Arrangement.spacedBy(5.dp)) {
            for (sweep in listOf("auto", "normal", "single")) {
                SelectKey(
                    formatSweep(sweep),
                    trigger?.sweep == sweep,
                    modifier = Modifier.weight(1f),
                ) { client.command("trigger.set", JSONObject().put("sweep", sweep)) }
            }
        }
        Row(
            Modifier.fillMaxWidth(),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(4.dp),
        ) {
            StepKey(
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
                Modifier.width(46.dp),
            )
            ValueField(formatValue(trigger?.level, "V"), Modifier.weight(1f))
            StepKey(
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
                Modifier.width(46.dp),
            )
            SelectKey(
                if (trigger?.slope == "falling") "↘" else "↗",
                false,
                modifier = Modifier.width(46.dp),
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
        Modifier.padding(top = 1.dp),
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
        StepKey("−", onDown, Modifier.width(46.dp))
        ValueField(label, Modifier.weight(1f))
        StepKey("+", onUp, Modifier.width(46.dp))
    }
}
