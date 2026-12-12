package nl.dgscope.remote.panel

import androidx.compose.foundation.background
import androidx.compose.foundation.border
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
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.ScopeKey

private data class HelpKey(val name: String, val icon: Glyph? = null)

private data class HelpGroup(val title: String, val keys: List<HelpKey>)

private val helpGroups = listOf(
    HelpGroup(
        "CHANNEL",
        listOf(HelpKey("CH1"), HelpKey("CH2")),
    ),
    HelpGroup(
        "ACQUIRE",
        listOf(
            HelpKey("START / STOP", PanelIcons.Start),
            HelpKey("SINGLE", PanelIcons.Single),
            HelpKey("AUTO", PanelIcons.Auto),
        ),
    ),
    HelpGroup("APP", listOf(HelpKey("SETTINGS", PanelIcons.Settings))),
    HelpGroup(
        "TRIGGER",
        listOf(
            HelpKey("NORM", PanelIcons.Norm),
            HelpKey("TRIG CH1", PanelIcons.Trigger1),
            HelpKey("TRIG CH2", PanelIcons.Trigger2),
            HelpKey("CENTER", PanelIcons.Center),
            HelpKey("SLOPE", PanelIcons.SlopeUp),
            HelpKey("A"),
        ),
    ),
    HelpGroup(
        "ANALYSIS",
        listOf(
            HelpKey("MARKER", PanelIcons.Marker),
            HelpKey("PLACE", PanelIcons.Place),
            HelpKey("FFT", PanelIcons.Fft),
            HelpKey("MATH", PanelIcons.Math),
            HelpKey("B"),
            HelpKey("C"),
        ),
    ),
    HelpGroup(
        "MODE",
        listOf(
            HelpKey("GEN", PanelIcons.Generator),
            HelpKey("DMM", PanelIcons.Dmm),
            HelpKey("VIRTUAL", PanelIcons.Virtual),
        ),
    ),
    HelpGroup(
        "DISPLAY",
        listOf(
            HelpKey("PERSIST", PanelIcons.Persist),
            HelpKey("AVERAGE", PanelIcons.Average),
            HelpKey("HISTORY", PanelIcons.History),
        ),
    ),
    HelpGroup(
        "KNOBS",
        listOf(
            HelpKey("V/DIV", PanelIcons.Knob),
            HelpKey("POSITION", PanelIcons.Knob),
            HelpKey("TIME", PanelIcons.Knob),
            HelpKey("TRIGGER", PanelIcons.Knob),
        ),
    ),
)

/** The full screen help page: every key of the panel with its sign and name. */
@Composable
fun PanelHelp(onClose: () -> Unit) {
    Column(
        Modifier
            .fillMaxSize()
            .background(ScopeColors.Background)
            .padding(12.dp),
    ) {
        Row(Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically) {
            Column(Modifier.weight(1f)) {
                Text("HELP", color = ScopeColors.Text, fontSize = 20.sp, lineHeight = 24.sp, fontWeight = FontWeight.Bold)
                Text(
                    "Every key per section. A, B and C are still free.",
                    color = ScopeColors.TextDim,
                    fontSize = 9.sp,
                    lineHeight = 11.sp,
                )
            }
            ScopeKey(
                "CLOSE",
                onClose,
                height = 36.dp,
                fontSize = 12.sp,
                modifier = Modifier.width(92.dp),
            )
        }
        Spacer(Modifier.height(10.dp))
        Column(
            Modifier
                .weight(1f)
                .verticalScroll(rememberScrollState()),
            verticalArrangement = Arrangement.spacedBy(8.dp),
        ) {
            for (group in helpGroups)
                HelpCard(group)
        }
    }
}

@Composable
private fun HelpCard(group: HelpGroup) {
    val shape = RoundedCornerShape(10.dp)
    Column(
        Modifier
            .fillMaxWidth()
            .clip(shape)
            .background(ScopeColors.Panel)
            .border(1.dp, ScopeColors.PanelEdge, shape)
            .padding(10.dp),
        verticalArrangement = Arrangement.spacedBy(8.dp),
    ) {
        Text(
            group.title,
            color = ScopeColors.TextDim,
            fontSize = 8.sp,
            lineHeight = 9.sp,
            fontWeight = FontWeight.Bold,
            letterSpacing = 1.sp,
        )
        Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
            for (row in group.keys.chunked(2)) {
                Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    for (key in row)
                        HelpEntry(key, Modifier.weight(1f))
                    if (row.size == 1)
                        Spacer(Modifier.weight(1f))
                }
            }
        }
    }
}

@Composable
private fun HelpEntry(key: HelpKey, modifier: Modifier = Modifier) {
    Row(
        modifier,
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(8.dp),
    ) {
        val shape = RoundedCornerShape(6.dp)
        Box(
            Modifier
                .size(34.dp)
                .clip(shape)
                .background(ScopeColors.Key)
                .border(1.dp, ScopeColors.KeyEdge, shape),
            contentAlignment = Alignment.Center,
        ) {
            if (key.icon != null)
                PanelGlyph(key.icon, ScopeColors.Text, Modifier.fillMaxSize(0.68f))
            else
                Text(
                    key.name,
                    color = ScopeColors.Text,
                    fontSize = 9.sp,
                    lineHeight = 11.sp,
                    fontWeight = FontWeight.Bold,
                    maxLines = 1,
                )
        }
        Text(
            key.name,
            color = ScopeColors.Text,
            fontSize = 10.sp,
            lineHeight = 12.sp,
            maxLines = 1,
        )
    }
}
