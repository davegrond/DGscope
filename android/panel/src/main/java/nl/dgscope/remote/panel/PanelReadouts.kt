package nl.dgscope.remote.panel

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import nl.dgscope.remote.RemoteState
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.formatValue

/** One thin line under the screen, as on the front of the meter. */
@Composable
fun PanelStrip(state: RemoteState) {
    val settings = state.settings
    Row(
        Modifier
            .fillMaxWidth()
            .height(26.dp)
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

/** Vpp, RMS and the frequency of channel 1, in the cyan of the meter display. */
@Composable
fun PanelReadings(state: RemoteState) {
    val values = state.measures[1]
    Row(
        Modifier
            .fillMaxWidth()
            .height(38.dp)
            .padding(horizontal = 12.dp, vertical = 1.dp),
        horizontalArrangement = Arrangement.spacedBy(8.dp),
    ) {
        Reading("Vpp", formatValue(values?.get("vpp"), "V"), Modifier.weight(1f))
        Reading("RMS", formatValue(values?.get("vrms"), "V"), Modifier.weight(1f))
        Reading("FREQ", formatValue(values?.get("frequency"), "Hz"), Modifier.weight(1f))
    }
}

@Composable
private fun Reading(label: String, value: String, modifier: Modifier = Modifier) {
    Column(modifier, horizontalAlignment = Alignment.CenterHorizontally) {
        Text(label, color = ScopeColors.TextDim, fontSize = 8.sp, lineHeight = 10.sp, textAlign = TextAlign.Center)
        Text(
            value,
            color = Color(0xFF63D8FF),
            fontSize = 13.sp,
            lineHeight = 15.sp,
            fontFamily = FontFamily.Monospace,
            maxLines = 1,
            textAlign = TextAlign.Center,
        )
    }
}
