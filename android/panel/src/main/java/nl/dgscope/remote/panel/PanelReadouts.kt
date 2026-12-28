package nl.dgscope.remote.panel

import nl.dgscope.remote.panelText
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxScope
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.lerp
import androidx.compose.ui.layout.Layout
import androidx.compose.ui.semantics.LiveRegionMode
import androidx.compose.ui.semantics.liveRegion
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import java.util.Locale
import nl.dgscope.remote.FrameRate
import nl.dgscope.remote.RemoteState
import nl.dgscope.remote.ScopeColors

internal const val PanelPlotAspect = 1.25f
private val StatusHeight = 24.dp

/**
 * The height the scope screen needs for a full-width plot with square
 * divisions. The plot keeps 10 by 8 divisions. The 12 dp is the bezel and
 * side padding; the 67 dp is the header, the status strip, the time ruler
 * and the padding above the plot.
 */
internal fun panelScopeHeight(width: Dp): Dp =
    (width - 12.dp) / PanelPlotAspect + 67.dp

/** The plot fills the width; its height follows from the 10 by 8 divisions. */
@Composable
internal fun PanelScopeScreen(
    state: RemoteState,
    rate: FrameRate,
    view: PlotView,
    span: Double,
    notice: String?,
    modifier: Modifier,
    content: @Composable BoxScope.() -> Unit,
) {
    Column(modifier.fillMaxWidth().panelBezel(11.dp, recessed = true).padding(1.dp)) {
        ScopeHeader(state)
        BoxWithConstraints(Modifier.fillMaxWidth().weight(1f).padding(horizontal = 5.dp)) {
            val showRuler = view == PlotView.Time && span > 0.0 && span.isFinite()
            val rulerHeight = if (showRuler) 13.dp else 0.dp
            // Full width first: the height follows from the room that is left
            // over, so a short window lowers the divisions instead of adding
            // side margins or a scroll bar.
            val plotHeight = (maxHeight - rulerHeight - 3.dp).coerceAtLeast(1.dp)
            Column(Modifier.fillMaxWidth().padding(top = 3.dp)) {
                Box(Modifier.fillMaxWidth().height(plotHeight), content = content)
                if (showRuler) TimeScale(span)
            }
            if (!notice.isNullOrBlank()) {
                Text(
                    panelText(notice),
                    Modifier.align(Alignment.TopCenter).padding(top = 9.dp)
                        .fillMaxWidth(0.58f)
                        .clip(RoundedCornerShape(4.dp))
                        .background(ScopeColors.Panel.copy(alpha = 0.97f))
                        .padding(horizontal = 6.dp, vertical = 3.dp)
                        .semantics { liveRegion = LiveRegionMode.Polite },
                    color = ScopeColors.Text, fontSize = 9.sp, lineHeight = 11.sp,
                    maxLines = 2, overflow = TextOverflow.Ellipsis,
                )
            }
        }
        ScopeStatus(state, rate)
    }
}

@Composable
private fun ScopeHeader(state: RemoteState) {
    val settings = state.settings
    val isRunning = settings?.running == true
    val statusInk = if (isRunning) ScopeColors.Run else ScopeColors.TextDim
    Row(
        Modifier.fillMaxWidth().height(25.dp).scopeStrip().padding(horizontal = 8.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(7.dp),
    ) {
        for (channel in 1..2) {
            val scale = settings?.channels?.firstOrNull { it.channel == channel }?.vdiv
            val accent = if (channel == 1) ScopeColors.Channel1 else ScopeColors.Channel2
            Row(horizontalArrangement = Arrangement.spacedBy(4.dp), verticalAlignment = Alignment.CenterVertically) {
                StripText("CH$channel", accent)
                StripText(compactPanelReading(scale, "V/div"))
            }
        }
        StripText(compactPanelReading(settings?.timebase, "s/div"), ScopeColors.Text)
        Spacer(Modifier.weight(1f))
        Row(horizontalArrangement = Arrangement.spacedBy(4.dp), verticalAlignment = Alignment.CenterVertically) {
            Box(Modifier.size(5.dp).clip(CircleShape).background(statusInk))
            StripText(if (isRunning) "RUN" else "STOP", statusInk)
        }
    }
}

@Composable
private fun ScopeStatus(state: RemoteState, rate: FrameRate) {
    val trigger = state.settings?.trigger
    val trig = if (trigger == null) "TRIG –"
        else "TRIG CH" + trigger.source + (if (trigger.slope == "falling") " ↘ " else " ↗ ") +
            compactPanelReading(trigger.level, "V")
    Row(
        Modifier.fillMaxWidth().height(StatusHeight).scopeStrip().padding(horizontal = 8.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.SpaceBetween,
    ) {
        StripText(trig, ScopeColors.Trigger)
        StripText("SOURCE " + rateText(rate.source))
        StripText("RECEIVED " + rateText(rate.received))
    }
}

internal fun Modifier.scopeStrip() = background(Brush.verticalGradient(listOf(
    lerp(ScopeColors.Panel, ScopeColors.Background, 0.16f),
    lerp(ScopeColors.Panel, ScopeColors.Background, 0.50f),
)))

private fun rateText(value: Double): String =
    if (!value.isFinite()) "–" else String.format(Locale.US, "%.1f fps", value)

@Composable
internal fun StripText(text: String, ink: Color = ScopeColors.TextDim) {
    Text(
        panelText(text), color = ink, fontSize = 9.sp, lineHeight = 11.sp, fontFamily = PanelMono,
        maxLines = 1, softWrap = false, overflow = TextOverflow.Ellipsis,
    )
}

/** Time offsets relative to the centre of the visible window. */
@Composable
private fun TimeScale(span: Double) {
    Layout(
        content = {
            for (i in 0..4) {
                val time = (i - 2) * span / 4.0
                val label = when {
                    i == 2 -> "0"
                    i < 2 -> compactPanelReading(time, "s").replace('-', '−')
                    else -> "+" + compactPanelReading(time, "s")
                }
                Text(panelText(label), color = ScopeColors.TextDim, fontSize = 8.sp, lineHeight = 10.sp,
                    fontFamily = PanelMono, maxLines = 1, softWrap = false)
            }
        },
        modifier = Modifier.fillMaxWidth().height(13.dp),
    ) { children, constraints ->
        val width = constraints.maxWidth
        val height = constraints.maxHeight
        val cells = children.map { it.measure(constraints.copy(minWidth = 0, minHeight = 0)) }
        layout(width, height) {
            cells.forEachIndexed { index, cell ->
                val x = (index * width / (cells.size - 1) - cell.width / 2).coerceIn(0, width - cell.width)
                cell.placeRelative(x, (height - cell.height) / 2)
            }
        }
    }
}

private val Measures = listOf(Triple("Vpp", "vpp", "V"), Triple("RMS", "vrms", "V"), Triple("FREQ", "frequency", "Hz"))

/** A two-channel LCD matrix uses the same colours as the traces above it. */
@Composable
fun PanelReadings(state: RemoteState, selected: Int) {
    Column(
        Modifier.fillMaxWidth().height(PanelMeasurementsHeight).panelBezel(7.dp, recessed = true)
            .padding(horizontal = 7.dp, vertical = 4.dp),
        verticalArrangement = Arrangement.spacedBy(3.dp),
    ) {
        Row(Modifier.fillMaxWidth().height(11.dp), horizontalArrangement = Arrangement.spacedBy(4.dp)) {
            Spacer(Modifier.width(39.dp))
            for ((label) in Measures) {
                Box(Modifier.weight(1f), contentAlignment = Alignment.Center) {
                    StripText(label)
                }
            }
        }
        for (channel in 1..2) {
            val ink = if (channel == 1) ScopeColors.Channel1 else ScopeColors.Channel2
            val readings = state.measures[channel]
            Row(
                Modifier.fillMaxWidth().weight(1f),
                horizontalArrangement = Arrangement.spacedBy(4.dp),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                Box(Modifier.width(39.dp), contentAlignment = Alignment.Center) {
                    val shape = RoundedCornerShape(4.dp)
                    Text(
                        panelText("CH$channel"),
                        Modifier.clip(shape)
                            .background(lerp(ScopeColors.Background, ink, 0.14f))
                            .border(1.dp, lerp(ScopeColors.PanelEdge, ink, if (channel == selected) 0.6f else 0.4f), shape)
                            .padding(horizontal = 4.dp, vertical = 2.dp),
                        color = ink, fontSize = 9.sp, lineHeight = 11.sp,
                        fontFamily = PanelMono, fontWeight = FontWeight.Bold, maxLines = 1,
                    )
                }
                for ((_, key, unit) in Measures) {
                    SegmentValue(scopeReading(readings?.get(key), unit), ink, Modifier.weight(1f), figureSize = 16.8.sp)
                }
            }
        }
    }
}
