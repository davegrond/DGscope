package nl.dgscope.remote.panel

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ColumnScope
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.RowScope
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.drawscope.clipRect
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import nl.dgscope.remote.ScopeColors

/** The plot yields height first, keeping the key positions independent of the reading. */
@Composable
internal fun InstrumentPanel(
    modifier: Modifier,
    keysHeight: Dp,
    message: String?,
    header: @Composable RowScope.() -> Unit,
    display: @Composable ColumnScope.() -> Unit,
    status: @Composable RowScope.() -> Unit,
    keys: @Composable ColumnScope.() -> Unit,
    readings: @Composable RowScope.() -> Unit,
) {
    BoxWithConstraints(modifier.fillMaxSize()) {
        val available = maxHeight - keysHeight - PanelMeasurementsHeight - PanelGap * 2
        val minimum = 218.dp
        val scroll = if (available < minimum) Modifier.verticalScroll(rememberScrollState()) else Modifier
        Column(Modifier.fillMaxSize().then(scroll), verticalArrangement = Arrangement.spacedBy(PanelGap)) {
            Column(
                Modifier.fillMaxWidth().height(maxOf(available, minimum))
                    .panelBezel(11.dp, recessed = true).padding(2.dp),
            ) {
                InstrumentStrip(header)
                Column(Modifier.fillMaxWidth().weight(1f), content = display)
                InstrumentStrip {
                    if (message.isNullOrBlank()) status() else StripText(message, ScopeColors.Text)
                }
            }
            Column(Modifier.fillMaxWidth().height(keysHeight), verticalArrangement = Arrangement.spacedBy(PanelGap),
                content = keys)
            Row(
                Modifier.fillMaxWidth().height(PanelMeasurementsHeight).panelBezel(7.dp, recessed = true),
                verticalAlignment = Alignment.CenterVertically,
                content = readings,
            )
        }
    }
}

@Composable
private fun InstrumentStrip(content: @Composable RowScope.() -> Unit) {
    Row(
        Modifier.fillMaxWidth().height(25.dp).scopeStrip().padding(horizontal = 8.dp),
        horizontalArrangement = Arrangement.SpaceBetween,
        verticalAlignment = Alignment.CenterVertically,
        content = content,
    )
}

@Composable
internal fun RowScope.InstrumentReading(label: String, value: String, ink: Color) {
    Column(
        Modifier.weight(1f),
        horizontalAlignment = Alignment.CenterHorizontally,
        verticalArrangement = Arrangement.spacedBy(5.dp),
    ) {
        StripText(label)
        SegmentValue(value, ink, figureSize = 19.sp, unitSize = 10.sp)
    }
}

/** Normalised points, with the origin at the lower left. Leave the grid visible while waiting. */
@Composable
internal fun InstrumentPlot(
    modifier: Modifier,
    ink: Color,
    count: Int,
    point: (Int) -> Offset,
) {
    Canvas(modifier.padding(5.dp)) {
        val w = size.width
        val h = size.height
        for (i in 0..10) {
            val x = i * w / 10
            drawLine(if (i == 5) ScopeColors.GridAxis else ScopeColors.Grid,
                Offset(x, 0f), Offset(x, h), 0.7.dp.toPx())
        }
        for (i in 0..8) {
            val y = i * h / 8
            drawLine(if (i == 4) ScopeColors.GridAxis else ScopeColors.Grid,
                Offset(0f, y), Offset(w, y), 0.7.dp.toPx())
        }
        if (count < 1) return@Canvas
        clipRect {
            val path = Path()
            for (i in 0 until count) {
                val p = point(i)
                val x = p.x * w
                val y = h * (1f - p.y)
                if (i == 0) path.moveTo(x, y) else path.lineTo(x, y)
                if (count == 1) drawCircle(ink, 3.dp.toPx(), Offset(x, y))
            }
            drawPath(path, ink.copy(alpha = 0.16f), style = Stroke(4.dp.toPx()))
            drawPath(path, ink, style = Stroke(1.55.dp.toPx()))
        }
    }
}
