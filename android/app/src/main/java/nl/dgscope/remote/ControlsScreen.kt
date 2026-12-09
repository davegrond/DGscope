package nl.dgscope.remote

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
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

@Composable
fun ControlsScreen(state: RemoteState, client: RemoteClient, modifier: Modifier = Modifier) {
    val settings = state.settings
    val trigger = settings?.trigger

    Column(
        modifier.fillMaxSize().padding(top = 8.dp),
        verticalArrangement = Arrangement.spacedBy(10.dp),
    ) {
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            Action("Run") { client.command("run") }
            Action("Stop") { client.command("stop") }
            Action("Single") { client.command("single") }
        }
        Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            Action("Auto") { client.command("autoscale") }
            Action("Centreer") { client.command("center") }
        }

        for (channel in 1..2) {
            val current = settings?.channels?.firstOrNull { it.channel == channel }
            StepperRow(
                label = "CH$channel " + formatValue(current?.vdiv, "V/div"),
                onDown = {
                    client.command(
                        "channel.set",
                        JSONObject().put("channel", channel)
                            .put("vdiv", step(current?.vdiv ?: 0.5, -1, VdivLadder)),
                    )
                },
                onUp = {
                    client.command(
                        "channel.set",
                        JSONObject().put("channel", channel)
                            .put("vdiv", step(current?.vdiv ?: 0.5, 1, VdivLadder)),
                    )
                },
            )
            StepperRow(
                label = "CH$channel offset " + formatValue(current?.offset, "V"),
                onDown = {
                    client.command(
                        "channel.set",
                        JSONObject().put("channel", channel)
                            .put("offset", (current?.offset ?: 0.0) - (current?.vdiv ?: 0.5) / 5.0),
                    )
                },
                onUp = {
                    client.command(
                        "channel.set",
                        JSONObject().put("channel", channel)
                            .put("offset", (current?.offset ?: 0.0) + (current?.vdiv ?: 0.5) / 5.0),
                    )
                },
            )
        }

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

        if (trigger != null) {
            StepperRow(
                label = "Trigger CH${trigger.source} " + formatValue(trigger.level, "V"),
                onDown = {
                    client.command(
                        "trigger.set",
                        JSONObject().put("level", trigger.level - triggerStep(settings)),
                    )
                },
                onUp = {
                    client.command(
                        "trigger.set",
                        JSONObject().put("level", trigger.level + triggerStep(settings)),
                    )
                },
            )
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                Action(if (trigger.slope == "rising") "Stijgend" else "Dalend") {
                    client.command(
                        "trigger.set",
                        JSONObject().put(
                            "slope",
                            if (trigger.slope == "rising") "falling" else "rising",
                        ),
                    )
                }
                Action("Bron CH${trigger.source}") {
                    client.command(
                        "trigger.set",
                        JSONObject().put("source", if (trigger.source == 1) 2 else 1),
                    )
                }
            }
        }
    }
}

private fun triggerStep(settings: Settings?): Double {
    val source = settings?.trigger?.source ?: 1
    val vdiv = settings?.channels?.firstOrNull { it.channel == source }?.vdiv ?: 0.5
    return (vdiv / 5.0).coerceAtLeast(0.001)
}

@Composable
private fun Action(label: String, onClick: () -> Unit) {
    Button(onClick = onClick) {
        Text(label, style = MaterialTheme.typography.labelMedium)
    }
}

@Composable
private fun StepperRow(label: String, onDown: () -> Unit, onUp: () -> Unit) {
    Row(Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically) {
        Text(label, modifier = Modifier.weight(1f), style = MaterialTheme.typography.bodyMedium)
        Button(
            onClick = onDown,
            colors = ButtonDefaults.textButtonColors(),
            contentPadding = androidx.compose.foundation.layout.PaddingValues(horizontal = 10.dp),
        ) {
            Text("−", style = MaterialTheme.typography.titleMedium)
        }
        Button(
            onClick = onUp,
            colors = ButtonDefaults.textButtonColors(),
            contentPadding = androidx.compose.foundation.layout.PaddingValues(horizontal = 10.dp),
        ) {
            Text("+", style = MaterialTheme.typography.titleMedium)
        }
    }
}
