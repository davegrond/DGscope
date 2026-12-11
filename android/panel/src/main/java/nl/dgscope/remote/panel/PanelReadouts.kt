package nl.dgscope.remote.panel

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import nl.dgscope.remote.RemoteState
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.ScopeKey
import nl.dgscope.remote.formatValue

/** One thin line under the screen, as on the front of the meter. */
@Composable
fun PanelStrip(state: RemoteState) {
    val settings = state.settings
    Row(
        Modifier
            .fillMaxWidth()
            .height(28.dp)
            .background(ScopeColors.Panel)
            .padding(horizontal = 10.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(14.dp),
    ) {
        for (channel in 1..2) {
            val current = settings?.channels?.firstOrNull { it.channel == channel }
            StripValue(
                "CH$channel",
                formatValue(current?.vdiv, "V"),
                if (channel == 1) ScopeColors.Channel1 else ScopeColors.Channel2,
            )
        }
        settings?.trigger?.let { trigger ->
            StripValue("TRIG", formatValue(trigger.level, "V"), ScopeColors.TextDim)
        }
    }
}

@Composable
private fun StripValue(label: String, value: String, color: Color) {
    Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(4.dp)) {
        Text(label, color = color, fontSize = 9.sp, lineHeight = 11.sp, fontWeight = FontWeight.Bold)
        Text(value, color = ScopeColors.Text, fontSize = 9.sp, lineHeight = 11.sp, fontFamily = FontFamily.Monospace)
    }
}

/**
 * The measurements of both channels, one line each. The meter measures CH1 and
 * CH2 all the time; the line of the channel that the knobs work on carries the
 * bright tag, so it is never a guess which channel the numbers belong to.
 */
@Composable
fun PanelReadings(state: RemoteState, selected: Int) {
    Column(Modifier.fillMaxWidth().padding(horizontal = 12.dp, vertical = 4.dp)) {
        for (channel in 1..2) {
            ReadingRow(state.measures[channel], channel, channel == selected)
        }
    }
}

@Composable
private fun ReadingRow(values: Map<String, Double>?, channel: Int, selected: Boolean) {
    val color = if (channel == 1) ScopeColors.Channel1 else ScopeColors.Channel2
    Row(
        Modifier.fillMaxWidth().height(48.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(8.dp),
    ) {
        Text(
            "CH$channel",
            color = if (selected) ScopeColors.ActiveText else ScopeColors.TextDim,
            fontSize = 10.sp,
            lineHeight = 12.sp,
            fontWeight = FontWeight.Bold,
            modifier = Modifier
                .clip(RoundedCornerShape(3.dp))
                .background(if (selected) color else ScopeColors.Button)
                .padding(horizontal = 5.dp, vertical = 2.dp),
        )
        Reading("Vpp", formatValue(values?.get("vpp"), "V"), selected, Modifier.weight(1f))
        Reading("RMS", formatValue(values?.get("vrms"), "V"), selected, Modifier.weight(1f))
        Reading("FREQ", formatValue(values?.get("frequency"), "Hz"), selected, Modifier.weight(1f))
    }
}

@Composable
private fun Reading(label: String, value: String, selected: Boolean, modifier: Modifier = Modifier) {
    Column(modifier, horizontalAlignment = Alignment.CenterHorizontally) {
        Text(label, color = ScopeColors.TextDim, fontSize = 8.sp, lineHeight = 10.sp, textAlign = TextAlign.Center)
        Text(
            value,
            color = if (selected) Color(0xFF63D8FF) else Color(0xFF8FA9B8),
            fontSize = 15.sp,
            lineHeight = 17.sp,
            fontFamily = FontFamily.Monospace,
            maxLines = 1,
            textAlign = TextAlign.Center,
        )
    }
}

/**
 * The marker keys and what the two lines measure: the time between them, the
 * frequency that belongs to it, and the change on each channel.
 */
@Composable
fun PanelMarkers(
    markersOn: Boolean,
    placed: MarkerPlace?,
    time: Double?,
    delta: Map<Int, Double?>,
    onToggle: () -> Unit,
    onPlace: () -> Unit,
) {
    val frequency = time?.let { if (it > 0.0) 1.0 / it else null }
    Row(
        Modifier
            .fillMaxWidth()
            .height(56.dp)
            .padding(horizontal = 12.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(8.dp),
    ) {
        ScopeKey(
            "MARKER",
            onClick = onToggle,
            active = markersOn,
            activeColor = ScopeColors.Accent,
            activeText = ScopeColors.ActiveText,
            activeEdge = ScopeColors.Accent,
            height = 44.dp,
            fontSize = 10.sp,
            modifier = Modifier.weight(1f),
        )
        ScopeKey(
            "PLAATS",
            onClick = onPlace,
            height = 44.dp,
            fontSize = 10.sp,
            modifier = Modifier.weight(1f),
        )
        Column(Modifier.weight(2.2f), verticalArrangement = Arrangement.Center) {
        
            Text(
                when {
                    placed != null -> "ΔT " + formatValue(time, "s") + " · " + formatValue(frequency, "Hz")
                    markersOn -> "geen periode gevonden"
                    else -> "markers uit"
                },
                color = ScopeColors.Text,
                fontSize = 10.sp,
                lineHeight = 12.sp,
                fontFamily = FontFamily.Monospace,
                maxLines = 1,
            )
            if (placed != null) {
                Row(horizontalArrangement = Arrangement.spacedBy(10.dp)) {
                    Text(
                        "CH1 ΔV " + formatValue(delta[1], "V"),
                        color = ScopeColors.Channel1,
                        fontSize = 9.sp,
                        lineHeight = 11.sp,
                        fontFamily = FontFamily.Monospace,
                    )
                    Text(
                        "CH2 ΔV " + formatValue(delta[2], "V"),
                        color = ScopeColors.Channel2,
                        fontSize = 9.sp,
                        lineHeight = 11.sp,
                        fontFamily = FontFamily.Monospace,
                    )
                }
            }
        }
    }
}
