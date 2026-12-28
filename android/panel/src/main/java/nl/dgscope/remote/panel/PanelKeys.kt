package nl.dgscope.remote.panel

import nl.dgscope.remote.panelText
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ColumnScope
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.RowScope
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import nl.dgscope.remote.RemoteState
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.ScopeCommands
import org.json.JSONObject

/** All 24 instrument keys stay on the front panel, with their original actions. */
@Composable
fun PanelKeyCards(
    state: RemoteState,
    commands: ScopeCommands,
    selected: Int,
    markersOn: Boolean,
    testOn: Boolean,
    view: PlotView,
    persist: Boolean,
    average: Int,
    back: Boolean,
    onSelect: (Int) -> Unit,
    onSettings: () -> Unit,
    onGenerator: () -> Unit,
    onMarkers: () -> Unit,
    onPlace: () -> Unit,
    onFft: () -> Unit,
    onMath: () -> Unit,
    onDmm: () -> Unit,
    onTest: () -> Unit,
    onPersist: () -> Unit,
    onAverage: () -> Unit,
    onBack: () -> Unit,
    onFifty: () -> Unit,
    onMeasure: () -> Unit,
    onShot: () -> Unit,
) {
    val settings = state.settings
    val running = settings?.running == true
    val trigger = settings?.trigger

    Column(Modifier.fillMaxWidth(), verticalArrangement = Arrangement.spacedBy(PanelGap)) {
        Row(Modifier.fillMaxWidth().height(70.dp), horizontalArrangement = Arrangement.spacedBy(PanelGap)) {
            KeyCard("CHANNEL", Modifier.weight(2f)) {
                KeyRow {
                    Key("CH1", active = selected == 1, accent = ScopeColors.Channel1, channel = true) { onSelect(1) }
                    Key("CH2", active = selected == 2, accent = ScopeColors.Channel2, channel = true) { onSelect(2) }
                }
            }
            KeyCard("ACQUIRE", Modifier.weight(3f)) {
                KeyRow {
                    Key(if (running) "STOP" else "START", if (running) PanelIcons.Stop else PanelIcons.Start) {
                        commands.command(if (running) "stop" else "run")
                    }
                    Key("SINGLE", PanelIcons.Single) { commands.command("single") }
                    Key("AUTO", PanelIcons.Auto, autoscale = true) { commands.command("autoscale") }
                }
            }
            KeyCard("APP", Modifier.weight(1.12f)) {
                KeyRow { Key("SETTINGS", PanelIcons.Settings, onClick = onSettings) }
            }
        }
        Row(Modifier.fillMaxWidth().height(124.dp), horizontalArrangement = Arrangement.spacedBy(PanelGap)) {
            KeyCard("TRIGGER", Modifier.weight(1f)) {
                KeyRow {
                    Key("NORM", PanelIcons.Norm, active = trigger?.sweep == "normal") {
                        commands.command("trigger.set", JSONObject().put("sweep", "normal"))
                    }
                    Key("TRIG CH1", PanelIcons.Trigger1, label = "TRIG 1",
                        active = trigger?.source == 1, accent = ScopeColors.Trigger) {
                        commands.command("trigger.set", JSONObject().put("source", 1))
                    }
                    Key("TRIG CH2", PanelIcons.Trigger2, label = "TRIG 2",
                        active = trigger?.source == 2, accent = ScopeColors.Trigger) {
                        commands.command("trigger.set", JSONObject().put("source", 2))
                    }
                }
                KeyRow {
                    Key("CENTER", PanelIcons.Center) { commands.command("center") }
                    val falling = trigger?.slope == "falling"
                    Key("SLOPE", if (falling) PanelIcons.SlopeDown else PanelIcons.SlopeUp) {
                        commands.command("trigger.set", JSONObject().put("slope", if (falling) "rising" else "falling"))
                    }
                    Key("50%", label = "LEVEL", symbol = "50%", onClick = onFifty)
                }
            }
            KeyCard("ANALYSIS", Modifier.weight(1f)) {
                KeyRow {
                    Key("MARKER", PanelIcons.Marker, active = markersOn, onClick = onMarkers)
                    Key("PLACE", PanelIcons.Place, onClick = onPlace)
                    Key("MEASURE", PanelIcons.Measure, onClick = onMeasure)
                }
                KeyRow {
                    Key("FFT", PanelIcons.Fft, active = view == PlotView.Spectrum, onClick = onFft)
                    Key("MATH", PanelIcons.Math, active = view == PlotView.Math, accent = ScopeColors.Run, onClick = onMath)
                    Key("SCREENSHOT", PanelIcons.Shot, label = "SHOT", onClick = onShot)
                }
            }
        }
        Row(Modifier.fillMaxWidth().height(70.dp), horizontalArrangement = Arrangement.spacedBy(PanelGap)) {
            KeyCard("MODE", Modifier.weight(1f)) {
                KeyRow {
                    Key("GEN", PanelIcons.Generator, onClick = onGenerator)
                    Key("DMM", PanelIcons.Dmm, onClick = onDmm)
                    Key("VIRTUAL", PanelIcons.Virtual, active = testOn, onClick = onTest)
                }
            }
            KeyCard("DISPLAY", Modifier.weight(1f)) {
                KeyRow {
                    Key("PERSIST", PanelIcons.Persist, active = persist, accent = ScopeColors.Channel1, onClick = onPersist)
                    Key("AVERAGE", PanelIcons.Average, active = average > 1, badge = if (average > 1) average.toString() else null,
                        onClick = onAverage)
                    Key("HISTORY", PanelIcons.History, active = back, accent = ScopeColors.Run, onClick = onBack)
                }
            }
        }
    }
}

@Composable
internal fun KeyCard(
    title: String,
    modifier: Modifier,
    content: @Composable ColumnScope.() -> Unit,
) {
    Column(
        modifier.fillMaxHeight().panelBezel(8.dp).padding(horizontal = 5.dp, vertical = 4.dp),
    ) {
        Text(
            panelText(title), Modifier.height(14.dp).padding(start = 1.dp),
            color = ScopeColors.TextDim, fontSize = 9.sp, lineHeight = 11.sp,
            fontWeight = FontWeight.Bold, letterSpacing = 1.15.sp,
        )
        Column(Modifier.fillMaxWidth().weight(1f), verticalArrangement = Arrangement.spacedBy(PanelGap), content = content)
    }
}

@Composable
internal fun ColumnScope.KeyRow(content: @Composable RowScope.() -> Unit) {
    Row(Modifier.fillMaxWidth().weight(1f), horizontalArrangement = Arrangement.spacedBy(PanelGap), content = content)
}

@Composable
internal fun RowScope.Key(
    description: String,
    icon: Glyph? = null,
    label: String = description,
    active: Boolean = false,
    accent: Color = ScopeColors.Accent,
    symbol: String? = null,
    badge: String? = null,
    channel: Boolean = false,
    autoscale: Boolean = false,
    enabled: Boolean = true,
    onClick: () -> Unit,
) {
    PanelControlKey(
        description, onClick, Modifier.weight(1f).fillMaxHeight(),
        icon = icon, label = label, active = active, accent = accent,
        symbol = symbol, badge = badge, channel = channel, autoscale = autoscale, enabled = enabled,
    )
}
