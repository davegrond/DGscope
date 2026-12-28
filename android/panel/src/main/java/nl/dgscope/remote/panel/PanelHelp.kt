package nl.dgscope.remote.panel

import nl.dgscope.remote.panelText
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import nl.dgscope.remote.MeterMode
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.ScopeKey

private data class HelpEntry(
    val name: String,
    val text: String,
    val icon: Glyph? = null,
    val short: String = name,
)

private data class HelpGroup(val title: String, val entries: List<HelpEntry>)

private val helpGroups = listOf(
    HelpGroup(
        "TOP BAR",
        listOf(
            HelpEntry("NOTES", "Stop the trace and write on the screen.", PanelIcons.Notes),
            HelpEntry("HELP", "Open this page.", PanelIcons.Help),
            HelpEntry("POWER", "Close the app.", PanelIcons.Power),
        ),
    ),
    HelpGroup(
        "SCREEN",
        listOf(
            HelpEntry("TAP LEFT / RIGHT", "Step the time base one place.", short = "TAP"),
            HelpEntry("TAP TOP / BOTTOM", "Step the selected channel's V/div one place.", short = "TAP"),
            HelpEntry("HOLD + DRAG", "Move the selected trace up or down.", short = "DRAG"),
            HelpEntry("DRAG A / B", "Move the A or B marker line.", short = "A/B"),
        ),
    ),
    HelpGroup(
        "KNOBS",
        listOf(
            HelpEntry("V/DIV", "Change the vertical scale of the selected channel.", PanelIcons.Knob),
            HelpEntry("POSITION", "Move the selected trace up or down.", PanelIcons.Knob),
            HelpEntry("TIME/DIV", "Change the time base. Only while the meter runs.", PanelIcons.Knob),
            HelpEntry("TRIGGER", "Set the trigger level.", PanelIcons.Knob),
        ),
    ),
    HelpGroup(
        "CHANNEL",
        listOf(
            HelpEntry("CH1", "Select channel 1 for the knobs, markers and steps."),
            HelpEntry("CH2", "Select channel 2 for the knobs, markers and steps."),
        ),
    ),
    HelpGroup(
        "ACQUIRE",
        listOf(
            HelpEntry("START / STOP", "Start a free-running sweep, or stop on the current frame.", PanelIcons.Start),
            HelpEntry("SINGLE", "Arm one sweep; the meter stops after the next trigger.", PanelIcons.Single),
            HelpEntry("AUTO", "Fit both traces and the time base to the screen.", PanelIcons.Auto),
        ),
    ),
    HelpGroup(
        "APP",
        listOf(
            HelpEntry("SETTINGS", "Open the theme, grid, link and version settings.", PanelIcons.Settings),
        ),
    ),
    HelpGroup(
        "TRIGGER",
        listOf(
            HelpEntry("NORM", "Wait for a trigger before each sweep.", PanelIcons.Norm),
            HelpEntry("TRIG CH1", "Use channel 1 as the trigger source.", PanelIcons.Trigger1),
            HelpEntry("TRIG CH2", "Use channel 2 as the trigger source.", PanelIcons.Trigger2),
            HelpEntry("CENTER", "Move the trigger point back to the centre of the screen.", PanelIcons.Center),
            HelpEntry("SLOPE", "Trigger on the rising or falling edge. Tap to switch.", PanelIcons.SlopeUp),
            HelpEntry("50% LEVEL", "Set the trigger level halfway between low and high.", short = "50%"),
        ),
    ),
    HelpGroup(
        "ANALYSIS",
        listOf(
            HelpEntry("MARKER", "Show or hide the A and B time markers.", PanelIcons.Marker),
            HelpEntry("PLACE", "Place the markers at useful points on the trace.", PanelIcons.Place),
            HelpEntry("MEASURE", "Open the measurement table for both channels.", PanelIcons.Measure),
            HelpEntry("FFT", "Show the frequency spectrum instead of the trace.", PanelIcons.Fft),
            HelpEntry("MATH", "Show CH1+CH2, CH1−CH2 or −CH1. Tap the plot to change it.", PanelIcons.Math),
            HelpEntry("SCREENSHOT", "Save a picture of the panel and share it.", PanelIcons.Shot),
        ),
    ),
    HelpGroup(
        "MODE",
        listOf(
            HelpEntry("GEN", "Open the generator controls.", PanelIcons.Generator),
            HelpEntry("DMM", "Open the multimeter.", PanelIcons.Dmm),
            HelpEntry("VIRTUAL", "Run the app's own test meter without a real instrument.", PanelIcons.Virtual),
        ),
    ),
    HelpGroup(
        "DISPLAY",
        listOf(
            HelpEntry("PERSIST", "Keep older sweeps on the screen as fading lines.", PanelIcons.Persist),
            HelpEntry("AVERAGE", "Average 4, 16 or 64 sweeps. Tap again to change the count.", PanelIcons.Average),
            HelpEntry("HISTORY", "Freeze the trace and step through the last frames. Tap the screen to go live.", PanelIcons.History),
        ),
    ),
)

/** The help page: every key and knob per section, with one line on its use. */
@Composable
fun PanelHelp(mode: MeterMode, onClose: () -> Unit) {
    val blank = remember { MutableInteractionSource() }
    Column(
        Modifier
            .fillMaxSize()
            .background(ScopeColors.Background)
            .clickable(interactionSource = blank, indication = null) {}
            .padding(horizontal = 10.dp, vertical = 8.dp),
    ) {
        Row(Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically) {
            Column(Modifier.weight(1f)) {
                Text(panelText("HELP"), color = ScopeColors.Text, fontSize = 18.sp, lineHeight = 21.sp, fontWeight = FontWeight.Bold)
                Text(
                    panelText("Every key per section, and what it does."),
                    color = ScopeColors.TextDim,
                    fontSize = 8.sp,
                    lineHeight = 10.sp,
                )
            }
            ScopeKey(
                "CLOSE",
                onClose,
                height = 32.dp,
                fontSize = 11.sp,
                modifier = Modifier.width(80.dp),
            )
        }
        Spacer(Modifier.height(8.dp))
        Column(
            Modifier.fillMaxWidth().weight(1f).verticalScroll(rememberScrollState()),
            verticalArrangement = Arrangement.spacedBy(6.dp),
        ) {
            if (mode != MeterMode.Scope) {
                val back = HelpEntry("SCOPE", stringResource(R.string.instrument_help_scope), PanelIcons.Scope)
                if (mode == MeterMode.Dmm) {
                    HelpCard(HelpGroup("MULTIMETER", listOf(
                        HelpEntry("TREND", stringResource(R.string.meter_help_trend), PanelIcons.Dmm),
                        HelpEntry("AUTO / HOLD / REL", stringResource(R.string.meter_help_flags), PanelIcons.Hold),
                        back,
                    )))
                } else {
                    HelpCard(HelpGroup("GENERATOR", listOf(
                        HelpEntry("FREQUENCY / DUTY", stringResource(R.string.gen_help_dials), PanelIcons.Knob),
                        HelpEntry("OUTPUT", stringResource(R.string.gen_help_preview), PanelIcons.Power),
                        HelpEntry("VIRTUAL PROBE", stringResource(R.string.gen_help_virtual), PanelIcons.Virtual),
                        back,
                    )))
                }
            }
            for (group in helpGroups)
                HelpCard(group)
        }
    }
}

@Composable
private fun HelpCard(group: HelpGroup) {
    val shape = RoundedCornerShape(9.dp)
    Column(
        Modifier
            .fillMaxWidth()
            .clip(shape)
            .background(ScopeColors.Panel)
            .border(1.dp, ScopeColors.PanelEdge, shape)
            .padding(horizontal = 9.dp, vertical = 7.dp),
        verticalArrangement = Arrangement.spacedBy(7.dp),
    ) {
        Text(
            panelText(group.title),
            color = ScopeColors.TextDim,
            fontSize = 8.sp,
            lineHeight = 9.sp,
            fontWeight = FontWeight.Bold,
            letterSpacing = 1.sp,
        )
        for (entry in group.entries)
            HelpRow(entry)
    }
}

@Composable
private fun HelpRow(entry: HelpEntry) {
    Row(
        Modifier.fillMaxWidth(),
        verticalAlignment = Alignment.Top,
        horizontalArrangement = Arrangement.spacedBy(8.dp),
    ) {
        val shape = RoundedCornerShape(6.dp)
        Box(
            Modifier
                .size(30.dp)
                .clip(shape)
                .background(ScopeColors.Key)
                .border(1.dp, ScopeColors.KeyEdge, shape),
            contentAlignment = Alignment.Center,
        ) {
            if (entry.icon != null)
                PanelGlyph(entry.icon, ScopeColors.Text, Modifier.fillMaxSize(0.7f))
            else
                Text(
                    panelText(entry.short),
                    color = ScopeColors.Text,
                    fontSize = 8.sp,
                    lineHeight = 10.sp,
                    fontWeight = FontWeight.Bold,
                    maxLines = 1,
                )
        }
        Column(Modifier.weight(1f)) {
            Text(
                panelText(entry.name),
                color = ScopeColors.Text,
                fontSize = 9.5.sp,
                lineHeight = 11.sp,
                fontWeight = FontWeight.Bold,
                maxLines = 1,
            )
            Text(
                panelText(entry.text),
                color = ScopeColors.TextDim,
                fontSize = 9.sp,
                lineHeight = 11.5.sp,
            )
        }
    }
}
