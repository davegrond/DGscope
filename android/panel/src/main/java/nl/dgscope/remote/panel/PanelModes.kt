package nl.dgscope.remote.panel

import nl.dgscope.remote.panelText
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.RowScope
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.mutableStateListOf
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import nl.dgscope.remote.Instrument
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.ScopeCommands
import nl.dgscope.remote.formatReading
import org.json.JSONObject

/** Order follows SYST:DMM:RES?, independently of the key layout. */
private data class DmmFunction(val label: String, val unit: String, val icon: Glyph?, val key: String = label)

private val DmmFunctions = listOf(
    DmmFunction("V DC", "V", PanelIcons.Dc),
    DmmFunction("V AC", "V", PanelIcons.Ac),
    DmmFunction("Resistance", "Ω", PanelIcons.Ohm, "OHM"),
    DmmFunction("Continuity", "Ω", PanelIcons.Continuity, "CONT"),
    DmmFunction("Diode", "V", PanelIcons.Diode, "DIODE"),
    DmmFunction("Capacitance", "F", PanelIcons.Capacitor, "CAP"),
    DmmFunction("A DC", "A", PanelIcons.Dc),
    DmmFunction("A AC", "A", PanelIcons.Ac),
    DmmFunction("mV DC", "V", PanelIcons.Dc),
    DmmFunction("mV AC", "V", PanelIcons.Ac),
    DmmFunction("mA DC", "A", PanelIcons.Dc),
    DmmFunction("mA AC", "A", PanelIcons.Ac),
    DmmFunction("Temperature", "°C", null, "TEMP"),
)

private val HealthText = listOf(
    "", "NO DATA", "BUSY", "INVALID VALUE", "NOT SUPPORTED",
    "INVALID PACKET", "OVERLOAD", "STALE", "I/O ERROR",
)

private const val TrendLength = 180

@Composable
fun PanelDmm(
    instrument: Instrument?,
    commands: ScopeCommands,
    message: String?,
    onScope: () -> Unit,
    modifier: Modifier = Modifier,
) {
    val dmm = instrument?.dmm
    val spec = dmm?.function?.let { DmmFunctions.getOrNull(it) }
    val health = HealthText.getOrNull(dmm?.health ?: -1).orEmpty()
    val value = dmm?.value?.takeIf { spec != null && dmm.valid && dmm.health == 0 && it.isFinite() }
    val unit = spec?.unit.orEmpty()
    val ink = ScopeColors.Led
    val history = remember(dmm?.function, dmm?.rel) { mutableStateListOf<Double>() }
    LaunchedEffect(dmm?.function, dmm?.rel, dmm?.seq, value, dmm?.hold) {
        if (value != null && dmm?.hold != true) {
            history.add(value)
            if (history.size > TrendLength) history.removeAt(0)
        }
    }
    val samples = history.toList()
    val low = samples.minOrNull()
    val high = samples.maxOrNull()
    val mean = if (samples.isEmpty()) null else samples.average()

    fun set(key: String, next: Any) = commands.command("dmm.set", JSONObject().put(key, next))

    @Composable
    fun RowScope.FunctionKey(index: Int) {
        val fn = DmmFunctions[index]
        Key(fn.label, fn.icon, label = fn.key, symbol = if (fn.icon == null) fn.unit else null,
            active = dmm?.function == index, accent = ink) { set("function", index) }
    }

    InstrumentPanel(
        modifier, PanelKeysHeight, message,
        header = {
            StripText("MULTIMETER", ScopeColors.Text)
            StripText(spec?.label ?: "–", ink)
            when {
                health.isNotEmpty() -> StripText(health, ScopeColors.Warning)
                dmm?.hold == true -> StripText("HOLD", ScopeColors.Trigger)
                value != null -> StripText("RUN", ScopeColors.Run)
                else -> StripText("–")
            }
        },
        display = {
            BoxWithConstraints(Modifier.fillMaxWidth().weight(0.35f), contentAlignment = Alignment.Center) {
                val digits = minOf(maxWidth.value / 6.4f, maxHeight.value * 0.6f, 68f) /
                    LocalDensity.current.fontScale
                when {
                    dmm?.health == 6 -> Text(panelText("OL"), color = ScopeColors.Warning, fontFamily = PanelMono, fontSize = digits.sp)
                    else -> SegmentValue(formatReading(value, unit), ink,
                        figureSize = digits.sp, unitSize = (digits * 0.42f).sp)
                }
            }
            Row(Modifier.fillMaxWidth().height(22.dp).scopeStrip(),
                horizontalArrangement = Arrangement.SpaceEvenly, verticalAlignment = Alignment.CenterVertically) {
                StripText("TREND")
                StripText(samples.size.toString() + " / " + TrendLength, ScopeColors.Text)
                if (value != null && dmm?.quantity == 5 && dmm.secondary.isFinite())
                    StripText(compactPanelReading(dmm.secondary, "Hz"), ScopeColors.Channel1)
            }
            InstrumentPlot(Modifier.fillMaxWidth().weight(0.65f), ink, samples.size) { i ->
                val y = if (high == null || low == null || high == low) 0.5f
                    else 0.1f + 0.8f * ((samples[i] - low) / (high - low)).toFloat()
                Offset(if (samples.size == 1) 0.5f else i.toFloat() / samples.lastIndex, y)
            }
        },
        status = {
            StripText(if (spec == null) "–" else if (dmm?.autoRange == true) "AUTO" else "MAN")
            StripText("Δ " + compactPanelReading(if (high == null || low == null) null else high - low, unit), ink)
            StripText(if (spec == null) "–" else if (dmm?.rel == true) "REL" else "ABS")
        },
        keys = {
            Row(Modifier.fillMaxWidth().weight(1f), horizontalArrangement = Arrangement.spacedBy(PanelGap)) {
                KeyCard(stringResource(R.string.meter_voltage), Modifier.weight(1f)) {
                    KeyRow { FunctionKey(0); FunctionKey(1) }
                    KeyRow { FunctionKey(8); FunctionKey(9) }
                }
                KeyCard(stringResource(R.string.meter_current), Modifier.weight(1f)) {
                    KeyRow { FunctionKey(6); FunctionKey(7) }
                    KeyRow { FunctionKey(10); FunctionKey(11) }
                }
            }
            Row(Modifier.fillMaxWidth().height(70.dp)) {
                KeyCard(stringResource(R.string.meter_components), Modifier.weight(1f)) {
                    KeyRow { for (index in listOf(2, 3, 4, 5, 12)) FunctionKey(index) }
                }
            }
            Row(Modifier.fillMaxWidth().height(70.dp), horizontalArrangement = Arrangement.spacedBy(PanelGap)) {
                KeyCard(stringResource(R.string.meter_measure), Modifier.weight(3f)) {
                    KeyRow {
                        Key("AUTO", PanelIcons.Auto, active = dmm?.autoRange == true,
                            enabled = spec != null, accent = ScopeColors.Run) { set("auto", dmm?.autoRange != true) }
                        Key("HOLD", PanelIcons.Hold, active = dmm?.hold == true,
                            enabled = spec != null, accent = ScopeColors.Trigger) { set("hold", dmm?.hold != true) }
                        Key("REL", PanelIcons.Relative, active = dmm?.rel == true,
                            enabled = spec != null) { set("rel", dmm?.rel != true) }
                    }
                }
                KeyCard("MODE", Modifier.weight(1f)) {
                    KeyRow { Key("SCOPE", PanelIcons.Scope, onClick = onScope) }
                }
            }
        },
        readings = {
            InstrumentReading("MIN", formatReading(low, unit), ScopeColors.Channel2)
            InstrumentReading(stringResource(R.string.meter_mean), formatReading(mean, unit), ink)
            InstrumentReading("MAX", formatReading(high, unit), ScopeColors.Channel1)
        },
    )
}
