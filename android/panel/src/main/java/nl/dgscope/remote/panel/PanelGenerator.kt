package nl.dgscope.remote.panel

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.runtime.Composable
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.unit.dp
import nl.dgscope.remote.GenLadder
import nl.dgscope.remote.GeneratorState
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.ScopeCommands
import nl.dgscope.remote.formatPercent
import nl.dgscope.remote.ladderStep
import org.json.JSONObject

private class GenShape(val command: String, val label: String) {
    val icon: Glyph = listOf((0..40).map {
        Offset(1f + it * 0.35f, 13f - 10f * generatorWave(command, 50.0, it / 40.0).toFloat())
    })
}

private val GenShapes = listOf(
    GenShape("SIN", "SINE"),
    GenShape("SQU", "SQUARE"),
    GenShape("TRI", "TRIANGLE"),
    GenShape("HALF", "HALF SINE"),
    GenShape("POS", "POSITIVE"),
    GenShape("RAMP", "SAWTOOTH"),
)

/** Collect the steps of a drag between two meter updates. Only confirmed values reach the LCD. */
private class DialTarget(var value: Double?)

@Composable
fun PanelGenerator(
    gen: GeneratorState?,
    virtual: Boolean,
    coupled: Set<Int>,
    message: String?,
    commands: ScopeCommands,
    onCouple: (Int, Boolean) -> Unit,
    onScope: () -> Unit,
    modifier: Modifier = Modifier,
) {
    val shape = when (val name = gen?.shape?.trim()?.uppercase()) {
        "SINE" -> "SIN"
        "SQUARE" -> "SQU"
        "TRIANGLE" -> "TRI"
        else -> name
    }
    val spec = GenShapes.firstOrNull { it.command == shape }
    val square = shape == "SQU"
    val frequency = gen?.frequency?.takeIf { it.isFinite() && it > 0.0 }
    val period = frequency?.let { 1.0 / it }
    val duty = gen?.duty?.takeIf { it in 0.0..100.0 }
    val output = gen?.output
    val ink = ScopeColors.Accent
    val hzTarget = remember(commands, frequency, shape) { DialTarget(frequency) }
    val dutyTarget = remember(commands, duty, shape) { DialTarget(duty) }

    fun set(key: String, next: Any) = commands.command("generator.set", JSONObject().put(key, next))

    InstrumentPanel(
        modifier, PanelDialsHeight + PanelGap + 244.dp, message,
        header = {
            StripText("GENERATOR", ScopeColors.Text)
            StripText(spec?.label ?: shape ?: "–", ink)
            when (output) {
                true -> StripText("OUTPUT ON", ScopeColors.Run)
                false -> StripText("OUTPUT OFF")
                null -> StripText("OUTPUT –")
            }
        },
        display = {
            Row(Modifier.fillMaxWidth().padding(horizontal = 10.dp, vertical = 6.dp),
                horizontalArrangement = Arrangement.SpaceBetween) {
                StripText("PREVIEW", ink)
                StripText(compactPanelReading(frequency, "Hz"), ScopeColors.Text)
            }
            // Two cycles across ten divisions, with one division of vertical headroom.
            val ready = spec != null && (!square || duty != null)
            InstrumentPlot(Modifier.fillMaxWidth().weight(1f), ink, if (ready) 1001 else 0) { i ->
                val x = i / 1000f
                val y = generatorWave(shape, duty ?: 50.0, i / 500.0)
                Offset(x, 0.125f + 0.75f * y.toFloat())
            }
        },
        status = {
            StripText("0 s")
            StripText(compactPanelReading(period, "s"))
            StripText(compactPanelReading(period?.times(2), "s"))
        },
        keys = {
            Row(Modifier.fillMaxWidth().height(PanelDialsHeight), horizontalArrangement = Arrangement.spacedBy(PanelGap)) {
                GeneratorDial("FREQUENCY", compactPanelReading(frequency, "Hz"),
                    ladderFraction(GenLadder, frequency), ink, frequency != null, Modifier.weight(1f)) { step ->
                    val next = ladderStep(hzTarget.value ?: return@GeneratorDial, step, GenLadder)
                    hzTarget.value = next
                    set("frequency", next)
                }
                GeneratorDial("DUTY", formatPercent(duty), (duty ?: 50.0).toFloat() / 100f,
                    ScopeColors.Trigger, square && duty != null, Modifier.weight(1f)) { step ->
                    val next = ((dutyTarget.value ?: return@GeneratorDial) + step).coerceIn(1.0, 99.0)
                    dutyTarget.value = next
                    set("duty", next)
                }
            }
            Row(Modifier.fillMaxWidth().weight(1f)) {
                KeyCard(stringResource(R.string.gen_shape), Modifier.weight(1f)) {
                    for (row in GenShapes.chunked(3)) {
                        KeyRow {
                            for (entry in row) {
                                Key(entry.label, entry.icon, active = spec == entry) {
                                    set("shape", entry.command)
                                    // Shape changes can reset the meter's frequency.
                                    hzTarget.value?.let { set("frequency", it) }
                                }
                            }
                        }
                    }
                }
            }
            Row(Modifier.fillMaxWidth().height(84.dp), horizontalArrangement = Arrangement.spacedBy(PanelGap)) {
                KeyCard("OUTPUT", Modifier.weight(1f)) {
                    KeyRow {
                        val label = when (output) { true -> "ON"; false -> "OFF"; null -> "–" }
                        Key("OUTPUT", PanelIcons.Power, label, active = output == true, accent = ScopeColors.Run,
                            enabled = output != null) { if (output != null) set("output", !output) }
                    }
                }
                KeyCard("VIRTUAL PROBE", Modifier.weight(2f)) {
                    KeyRow {
                        for (channel in 1..2) {
                            Key("CH" + channel, active = virtual && channel in coupled,
                                accent = if (channel == 1) ScopeColors.Channel1 else ScopeColors.Channel2,
                                channel = true, enabled = virtual) { onCouple(channel, channel !in coupled) }
                        }
                    }
                }
                KeyCard("MODE", Modifier.weight(1f)) {
                    KeyRow { Key("SCOPE", PanelIcons.Scope, onClick = onScope) }
                }
            }
        },
        readings = {
            InstrumentReading("FREQ", compactPanelReading(frequency, "Hz"), ink)
            InstrumentReading(stringResource(R.string.gen_period), compactPanelReading(period, "s"), ScopeColors.Led)
            if (square) {
                val high = if (period != null && duty != null) period * duty / 100.0 else null
                InstrumentReading(stringResource(R.string.gen_width), compactPanelReading(high, "s"), ScopeColors.Trigger)
            } else {
                InstrumentReading(stringResource(R.string.gen_scale), compactPanelReading(period?.div(5), "s"), ScopeColors.Time)
            }
        },
    )
}

@Composable
private fun GeneratorDial(
    name: String, value: String, fraction: Float, ink: Color, enabled: Boolean,
    modifier: Modifier, onStep: (Int) -> Unit,
) {
    Row(
        modifier.height(PanelDialsHeight).panelBezel(9.dp, recessed = true).padding(5.dp, 2.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        PanelControlKey("$name −", { onStep(-1) }, Modifier.weight(0.62f).height(58.dp),
            icon = PanelIcons.Minus, label = null, enabled = enabled)
        PanelKnob(name, value, fraction, ink, enabled, onStep)
        PanelControlKey("$name +", { onStep(1) }, Modifier.weight(0.62f).height(58.dp),
            icon = PanelIcons.Plus, label = null, enabled = enabled)
    }
}
