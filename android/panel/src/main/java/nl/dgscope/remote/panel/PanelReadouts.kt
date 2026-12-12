package nl.dgscope.remote.panel

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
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
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import java.util.Locale
import nl.dgscope.remote.FrameRate
import nl.dgscope.remote.RemoteState
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.ScopeKey
import nl.dgscope.remote.formatValue

/**
 * The status bar under the screen: the V/div of both channels, the trigger
 * level, the frame rate of the meter and of the app, and one line for every
 * message. All text of the app lands here, so the panel itself stays free of
 * loose labels.
 */
@Composable
fun PanelStrip(state: RemoteState, text: String?, rate: FrameRate) {
    val settings = state.settings
    Column(
        Modifier
            .fillMaxWidth()
            .height(52.dp)
            .background(ScopeColors.Panel)
            .padding(horizontal = 10.dp, vertical = 3.dp),
        verticalArrangement = Arrangement.Center,
    ) {
        Row(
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
        Row(
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(5.dp),
        ) {
            StripLabel("SOURCE")
            StripRate(rate.source)
            Text("·", color = ScopeColors.TextDim, fontSize = 9.sp, lineHeight = 11.sp)
            StripLabel("RECEIVED")
            StripRate(rate.received)
        }
        Text(
            text.orEmpty(),
            color = ScopeColors.TextDim,
            fontSize = 9.sp,
            lineHeight = 11.sp,
            maxLines = 1,
            overflow = TextOverflow.Ellipsis,
        )
    }
}

@Composable
private fun StripLabel(text: String) {
    Text(
        text,
        color = ScopeColors.TextDim,
        fontSize = 8.sp,
        lineHeight = 10.sp,
        fontWeight = FontWeight.Bold,
    )
}

@Composable
private fun StripRate(value: Double) {
    Text(
        if (value.isNaN()) "–" else String.format(Locale.US, "%.1f fps", value),
        color = ScopeColors.Text,
        fontSize = 9.sp,
        lineHeight = 11.sp,
        fontFamily = FontFamily.Monospace,
    )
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
        Modifier.fillMaxWidth().padding(vertical = 2.dp),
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
            color = if (selected) ScopeColors.Led else ScopeColors.TextDim,
            fontSize = 15.sp,
            lineHeight = 17.sp,
            fontFamily = FontFamily.Monospace,
            maxLines = 1,
            textAlign = TextAlign.Center,
        )
    }
}

/**
 * The marker, view and virtual keys. They are the same size as every other
 * key, so the row can hold five without a new size.
 */
@Composable
fun PanelMarkers(
    markersOn: Boolean,
    testOn: Boolean,
    view: PlotView,
    onToggle: () -> Unit,
    onPlace: () -> Unit,
    onFft: () -> Unit,
    onMath: () -> Unit,
    onDmm: () -> Unit,
    onTest: () -> Unit,
) {
    Row(
        Modifier
            .fillMaxWidth()
            .padding(horizontal = 12.dp)
            .padding(top = 4.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(6.dp),
    ) {
        ScopeKey(
            "MARKER",
            onClick = onToggle,
            active = markersOn,
            activeColor = ScopeColors.Accent,
            activeText = ScopeColors.ActiveText,
            activeEdge = ScopeColors.Accent,
            height = 40.dp,
            fontSize = 9.sp,
            modifier = Modifier.weight(1f),
        )
        ScopeKey(
            "PLACE",
            onClick = onPlace,
            height = 40.dp,
            fontSize = 9.sp,
            modifier = Modifier.weight(1f),
        )
        ScopeKey(
            "FFT",
            onClick = onFft,
            active = view == PlotView.Spectrum,
            activeColor = ScopeColors.Accent,
            activeText = ScopeColors.ActiveText,
            activeEdge = ScopeColors.Accent,
            height = 40.dp,
            fontSize = 9.sp,
            modifier = Modifier.weight(1f),
        )
        ScopeKey(
            "MATH",
            onClick = onMath,
            active = view == PlotView.Math,
            activeColor = ScopeColors.Run,
            activeText = ScopeColors.ActiveText,
            activeEdge = ScopeColors.Run,
            height = 40.dp,
            fontSize = 9.sp,
            modifier = Modifier.weight(1f),
        )
        ScopeKey(
            "DMM",
            onClick = onDmm,
            height = 40.dp,
            fontSize = 9.sp,
            textColor = ScopeColors.Accent,
            modifier = Modifier.weight(1f),
        )
        ScopeKey(
            "VIRTUAL",
            onClick = onTest,
            active = testOn,
            activeColor = ScopeColors.Run,
            activeText = ScopeColors.ActiveText,
            activeEdge = ScopeColors.Run,
            height = 40.dp,
            fontSize = 9.sp,
            modifier = Modifier.weight(1f),
        )
    }
}
