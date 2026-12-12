package nl.dgscope.remote.panel

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.RowScope
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import nl.dgscope.remote.RemoteState
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.ScopeCommands
import nl.dgscope.remote.ScopeKey
import org.json.JSONObject

/**
 * The keys under the knobs, in cards of related functions: the channels, the
 * acquisition keys, the trigger, the analysis keys, the screens and the display
 * keys. Every card holds one, two or three keys on a row; the card weights
 * follow the number of keys, so every key in every card is the same size.
 */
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

    Column(
        Modifier
            .fillMaxWidth()
            .padding(horizontal = 12.dp)
            .padding(top = 4.dp),
        verticalArrangement = Arrangement.spacedBy(8.dp),
    ) {
        Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            KeyCard("CHANNEL", Modifier.weight(cardWeight(2))) {
                KeyRow {
                    Key(
                        "CH1",
                        Modifier.weight(1f),
                        active = selected == 1,
                        activeColor = ScopeColors.Channel1,
                        activeText = ScopeColors.ActiveText,
                    ) { onSelect(1) }
                    Key(
                        "CH2",
                        Modifier.weight(1f),
                        active = selected == 2,
                        activeColor = ScopeColors.Channel2,
                        activeText = ScopeColors.ActiveText,
                    ) { onSelect(2) }
                }
            }
            KeyCard("ACQUIRE", Modifier.weight(cardWeight(3))) {
                KeyRow {
                    PanelIconKey(
                        if (running) PanelIcons.Stop else PanelIcons.Start,
                        if (running) "STOP" else "START",
                        { commands.command(if (running) "stop" else "run") },
                        Modifier.weight(1f),
                        active = running,
                        activeColor = ScopeColors.Warning,
                        activeText = ScopeColors.ActiveText,
                        activeEdge = ScopeColors.Warning,
                        textColor = if (running) ScopeColors.Warning else null,
                    )
                    PanelIconKey(
                        PanelIcons.Single,
                        "SINGLE",
                        { commands.command("single") },
                        Modifier.weight(1f),
                    )
                    PanelIconKey(
                        PanelIcons.Auto,
                        "AUTO",
                        { commands.command("autoscale") },
                        Modifier.weight(1f),
                    )
                }
            }
            KeyCard("APP", Modifier.weight(cardWeight(1))) {
                KeyRow {
                    PanelIconKey(PanelIcons.Settings, "SETTINGS", onSettings, Modifier.weight(1f))
                }
            }
        }
        Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            KeyCard("TRIGGER", Modifier.weight(1f)) {
                KeyRow {
                    PanelIconKey(
                        PanelIcons.Norm,
                        "NORM",
                        { commands.command("trigger.set", JSONObject().put("sweep", "normal")) },
                        Modifier.weight(1f),
                        active = trigger?.sweep == "normal",
                    )
                    PanelIconKey(
                        PanelIcons.Trigger1,
                        "TRIG CH1",
                        { commands.command("trigger.set", JSONObject().put("source", 1)) },
                        Modifier.weight(1f),
                        active = trigger?.source == 1,
                        activeColor = ScopeColors.Channel1,
                        activeText = ScopeColors.ActiveText,
                        activeEdge = ScopeColors.Channel1,
                    )
                    PanelIconKey(
                        PanelIcons.Trigger2,
                        "TRIG CH2",
                        { commands.command("trigger.set", JSONObject().put("source", 2)) },
                        Modifier.weight(1f),
                        active = trigger?.source == 2,
                        activeColor = ScopeColors.Channel2,
                        activeText = ScopeColors.ActiveText,
                        activeEdge = ScopeColors.Channel2,
                    )
                }
                KeyRow {
                    PanelIconKey(
                        PanelIcons.Center,
                        "CENTER",
                        { commands.command("center") },
                        Modifier.weight(1f),
                    )
                    PanelIconKey(
                        if (trigger?.slope == "falling") PanelIcons.SlopeDown else PanelIcons.SlopeUp,
                        "SLOPE",
                        {
                            commands.command(
                                "trigger.set",
                                JSONObject().put("slope", if (trigger?.slope == "falling") "rising" else "falling"),
                            )
                        },
                        Modifier.weight(1f),
                    )
                    Key("50%", Modifier.weight(1f), textColor = ScopeColors.Trigger) { onFifty() }
                }
            }
            KeyCard("ANALYSIS", Modifier.weight(1f)) {
                KeyRow {
                    PanelIconKey(
                        PanelIcons.Marker,
                        "MARKER",
                        onMarkers,
                        Modifier.weight(1f),
                        active = markersOn,
                        activeColor = ScopeColors.Accent,
                        activeText = ScopeColors.ActiveText,
                        activeEdge = ScopeColors.Accent,
                    )
                    PanelIconKey(PanelIcons.Place, "PLACE", onPlace, Modifier.weight(1f))
                    PanelIconKey(PanelIcons.Measure, "MEASURE", onMeasure, Modifier.weight(1f))
                }
                KeyRow {
                    PanelIconKey(
                        PanelIcons.Fft,
                        "FFT",
                        onFft,
                        Modifier.weight(1f),
                        active = view == PlotView.Spectrum,
                        activeColor = ScopeColors.Accent,
                        activeText = ScopeColors.ActiveText,
                        activeEdge = ScopeColors.Accent,
                    )
                    PanelIconKey(
                        PanelIcons.Math,
                        "MATH",
                        onMath,
                        Modifier.weight(1f),
                        active = view == PlotView.Math,
                        activeColor = ScopeColors.Run,
                        activeText = ScopeColors.ActiveText,
                        activeEdge = ScopeColors.Run,
                    )
                    PanelIconKey(PanelIcons.Shot, "SCREENSHOT", onShot, Modifier.weight(1f))
                }
            }
        }
        Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            KeyCard("MODE", Modifier.weight(1f)) {
                KeyRow {
                    PanelIconKey(PanelIcons.Generator, "GEN", onGenerator, Modifier.weight(1f))
                    PanelIconKey(PanelIcons.Dmm, "DMM", onDmm, Modifier.weight(1f))
                    PanelIconKey(
                        PanelIcons.Virtual,
                        "VIRTUAL",
                        onTest,
                        Modifier.weight(1f),
                        active = testOn,
                        activeColor = ScopeColors.Run,
                        activeText = ScopeColors.ActiveText,
                        activeEdge = ScopeColors.Run,
                    )
                }
            }
            KeyCard("DISPLAY", Modifier.weight(1f)) {
                KeyRow {
                    PanelIconKey(
                        PanelIcons.Persist,
                        "PERSIST",
                        onPersist,
                        Modifier.weight(1f),
                        active = persist,
                        activeColor = ScopeColors.Channel1,
                        activeText = ScopeColors.ActiveText,
                        activeEdge = ScopeColors.Channel1,
                    )
                    PanelIconKey(
                        PanelIcons.Average,
                        "AVERAGE",
                        onAverage,
                        Modifier.weight(1f),
                        active = average > 1,
                        activeColor = ScopeColors.Accent,
                        activeText = ScopeColors.ActiveText,
                        activeEdge = ScopeColors.Accent,
                        badge = if (average > 1) average.toString() else null,
                    )
                    PanelIconKey(
                        PanelIcons.History,
                        "HISTORY",
                        onBack,
                        Modifier.weight(1f),
                        active = back,
                        activeColor = ScopeColors.Run,
                        activeText = ScopeColors.ActiveText,
                        activeEdge = ScopeColors.Run,
                    )
                }
            }
        }
    }
}

/**
 * A card frame with its name on top. The fill sits between the screen and the
 * keys, so a group reads as one block without a line between the keys.
 */
@Composable
private fun KeyCard(
    title: String,
    modifier: Modifier = Modifier,
    content: @Composable () -> Unit,
) {
    val shape = RoundedCornerShape(10.dp)
    Column(
        modifier
            .clip(shape)
            .background(ScopeColors.Panel)
            .border(1.dp, ScopeColors.PanelEdge, shape)
            .padding(6.dp),
        verticalArrangement = Arrangement.spacedBy(6.dp),
    ) {
        Text(
            title,
            color = ScopeColors.TextDim,
            fontSize = 8.sp,
            lineHeight = 9.sp,
            fontWeight = FontWeight.Bold,
            letterSpacing = 1.sp,
            modifier = Modifier.padding(start = 2.dp),
        )
        content()
    }
}

/** One row of keys in a card. */
@Composable
private fun KeyRow(content: @Composable RowScope.() -> Unit) {
    Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(6.dp)) { content() }
}

/**
 * The share of a card row for a card with [columns] keys. The fixed part pays
 * for the card padding and the gaps, so the keys themselves keep one width.
 */
private fun cardWeight(columns: Int): Float = columns * 56f + 6f

/** A key with text instead of an icon, for the channels and 50%. */
@Composable
private fun Key(
    text: String,
    modifier: Modifier = Modifier,
    active: Boolean = false,
    activeColor: Color = ScopeColors.KeyOn,
    activeText: Color = ScopeColors.KeyOnText,
    textColor: Color = ScopeColors.Text,
    onClick: () -> Unit,
) {
    ScopeKey(
        text,
        onClick = onClick,
        modifier = modifier,
        active = active,
        activeColor = activeColor,
        activeText = activeText,
        textColor = textColor,
        height = 40.dp,
        fontSize = 12.sp,
    )
}
