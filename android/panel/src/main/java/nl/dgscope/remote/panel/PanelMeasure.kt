package nl.dgscope.remote.panel

import nl.dgscope.remote.panelText
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import nl.dgscope.remote.RemoteState
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.ScopeKey
import nl.dgscope.remote.Settings
import nl.dgscope.remote.formatSweep
import nl.dgscope.remote.formatTime
import nl.dgscope.remote.formatValue
import kotlin.math.abs

/**
 * The measurement page: the numbers of both channels next to each other, and
 * the trigger, time and marker values under them. It reads the live state, so
 * the numbers keep moving while the page is open.
 */
@Composable
fun PanelMeasure(
    host: String,
    state: RemoteState,
    markersOn: Boolean,
    markerTime: Double?,
    delta1: Double?,
    delta2: Double?,
    onClose: () -> Unit,
) {
    val video = androidx.compose.runtime.remember { androidx.compose.runtime.mutableStateOf(false) }
    if (video.value) {
        PanelVideo(host) { video.value = false }
        return
    }
    Column(
        Modifier
            .fillMaxSize()
            .background(ScopeColors.Background)
            .padding(horizontal = 12.dp, vertical = 8.dp),
    ) {
        Row(Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically) {
            Column(Modifier.weight(1f)) {
                Text(panelText("MEASURE"), color = ScopeColors.Text, fontSize = 18.sp, lineHeight = 21.sp, fontWeight = FontWeight.Bold)
                Text(
                    panelText("Both channels, from the meter."),
                    color = ScopeColors.TextDim,
                    fontSize = 8.sp,
                    lineHeight = 10.sp,
                )
            }
            ScopeKey("VIDEO", { video.value = true }, height = 32.dp, fontSize = 11.sp,
                modifier = Modifier.width(68.dp))
            Spacer(Modifier.width(6.dp))
            ScopeKey(
                "CLOSE",
                onClose,
                height = 32.dp,
                fontSize = 11.sp,
                modifier = Modifier.width(80.dp),
            )
        }
        Spacer(Modifier.height(8.dp))
        Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
            for (channel in 1..2)
                ChannelMeasures(channel, state.measures[channel])
            SetupMeasures(state.settings, markersOn, markerTime, delta1, delta2)
        }
    }
}

@Composable
private fun ChannelMeasures(channel: Int, values: Map<String, Double>?) {
    val color = if (channel == 1) ScopeColors.Channel1 else ScopeColors.Channel2
    val frequency = values?.get("frequency")
    val period = values?.get("period") ?: frequency?.takeIf { it > 0.0 }?.let { 1.0 / it }
    val shape = RoundedCornerShape(9.dp)
    Row(
        Modifier
            .fillMaxWidth()
            .clip(shape)
            .background(ScopeColors.Panel)
            .border(1.dp, ScopeColors.PanelEdge, shape)
            .padding(horizontal = 10.dp, vertical = 9.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(6.dp),
    ) {
        Text(
            panelText("CH$channel"),
            color = ScopeColors.ActiveText,
            fontSize = 10.sp,
            fontWeight = FontWeight.Bold,
            modifier = Modifier
                .clip(RoundedCornerShape(3.dp))
                .background(color)
                .padding(horizontal = 5.dp, vertical = 3.dp),
        )
        MeasureValue("VPP", formatValue(values?.get("vpp"), "V"), Modifier.weight(1f))
        MeasureValue("RMS", formatValue(values?.get("vrms"), "V"), Modifier.weight(1f))
        MeasureValue("FREQ", formatValue(frequency, "Hz"), Modifier.weight(1f))
        MeasureValue("PERIOD", formatValue(period, "s"), Modifier.weight(1f))
    }
}

@Composable
private fun MeasureValue(label: String, value: String, modifier: Modifier = Modifier) {
    Column(modifier, horizontalAlignment = Alignment.CenterHorizontally) {
        Text(panelText(label), color = ScopeColors.TextDim, fontSize = 8.sp, lineHeight = 10.sp)
        Text(
            value,
            color = ScopeColors.Text,
            fontSize = 12.sp,
            lineHeight = 15.sp,
            fontFamily = FontFamily.Monospace,
            maxLines = 1,
        )
    }
}

@Composable
private fun SetupMeasures(
    settings: Settings?,
    markersOn: Boolean,
    markerTime: Double?,
    delta1: Double?,
    delta2: Double?,
) {
    val trigger = settings?.trigger
    val shape = RoundedCornerShape(9.dp)
    Column(
        Modifier
            .fillMaxWidth()
            .clip(shape)
            .background(ScopeColors.Panel)
            .border(1.dp, ScopeColors.PanelEdge, shape)
            .padding(horizontal = 10.dp, vertical = 7.dp),
        verticalArrangement = Arrangement.spacedBy(5.dp),
    ) {
        Text(
            panelText("SETUP"),
            color = ScopeColors.TextDim,
            fontSize = 8.sp,
            lineHeight = 9.sp,
            fontWeight = FontWeight.Bold,
            letterSpacing = 1.sp,
        )
        SetupLine(
            "TRIGGER",
            "${formatSweep(trigger?.sweep ?: "auto")} · CH${trigger?.source ?: 1} · " +
                "${if (trigger?.slope == "falling") "falling" else "rising"} · " +
                formatValue(trigger?.level, "V"),
        )
        SetupLine("TIME", formatTime(settings?.timebase))
        if (markersOn) {
            SetupLine(
                "MARKERS",
                "ΔT " + formatValue(markerTime, "s") +
                    " · " + formatValue(markerTime?.takeIf { it != 0.0 }?.let { 1.0 / abs(it) }, "Hz") +
                    " · ΔV CH1 " + formatValue(delta1, "V") +
                    " · CH2 " + formatValue(delta2, "V"),
            )
        }
    }
}

@Composable
private fun SetupLine(label: String, value: String) {
    Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
        Text(
            panelText(label),
            color = ScopeColors.TextDim,
            fontSize = 9.sp,
            lineHeight = 12.sp,
            fontWeight = FontWeight.Bold,
            modifier = Modifier.width(64.dp),
        )
        Text(
            value,
            color = ScopeColors.Text,
            fontSize = 10.sp,
            lineHeight = 12.sp,
            fontFamily = FontFamily.Monospace,
        )
    }
}
