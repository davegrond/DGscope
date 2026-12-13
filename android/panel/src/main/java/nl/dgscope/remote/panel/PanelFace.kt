package nl.dgscope.remote.panel

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.WindowInsets
import androidx.compose.foundation.layout.WindowInsetsSides
import androidx.compose.foundation.layout.displayCutout
import androidx.compose.foundation.layout.only
import androidx.compose.foundation.layout.windowInsetsPadding
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.shadow
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.lerp
import androidx.compose.ui.text.font.Font
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.TextUnit
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.formatReading
import nl.dgscope.remote.formatValue

internal val PanelHeaderHeight = 48.dp
internal val PanelDialsHeight = 98.dp
internal val PanelKeysHeight = 274.dp
internal val PanelMeasurementsHeight = 61.dp
internal val PanelGap = 5.dp
internal val PanelMono = FontFamily.Monospace
private val PanelSegments = FontFamily(Font(R.font.zoyi_segments))

/**
 * The panel face fills the top edge, also under a camera hole. Only a cutout
 * at the side or the bottom keeps the content clear; the header already leaves
 * its middle free for a hole at the top.
 */
@Composable
internal fun Modifier.panelCutoutPadding(): Modifier =
    windowInsetsPadding(
        WindowInsets.displayCutout.only(WindowInsetsSides.Horizontal + WindowInsetsSides.Bottom),
    )

/** Reflect light from the upper edge of the housing and leave a dark lower edge. */
internal fun Modifier.panelHousing(): Modifier {
    val shape = RoundedCornerShape(17.dp)
    return clip(shape)
        .background(Brush.verticalGradient(listOf(
            lerp(ScopeColors.Panel, ScopeColors.Text, 0.08f),
            ScopeColors.Panel,
            lerp(ScopeColors.Panel, ScopeColors.Background, 0.25f),
        )))
        .border(1.dp, Brush.verticalGradient(listOf(
            lerp(ScopeColors.PanelEdge, ScopeColors.Text, 0.30f),
            ScopeColors.PanelEdge,
            lerp(ScopeColors.PanelEdge, ScopeColors.Background, 0.20f),
        )), shape)
}

internal fun Modifier.panelBezel(radius: Dp, recessed: Boolean = false): Modifier {
    val shape = RoundedCornerShape(radius)
    val face = ScopeColors.Panel
    val well = ScopeColors.Background
    val top = if (recessed) well else lerp(face, ScopeColors.Text, 0.035f)
    val bottom = if (recessed) lerp(well, face, 0.26f) else lerp(face, well, 0.30f)
    return shadow(if (recessed) 2.dp else 1.dp, shape, clip = false)
        .clip(shape)
        .background(Brush.verticalGradient(listOf(top, bottom)))
        .border(1.dp, ScopeColors.PanelEdge, shape)
}

/** Exact engineering units, without unnecessary zeros on a scale or step. */
internal fun compactPanelReading(value: Double?, unit: String): String {
    val (number, suffix) = panelValueParts(formatReading(value, unit))
    val compact = if ('.' in number) number.trimEnd('0').trimEnd('.') else number
    return if (suffix.isEmpty()) compact else "$compact $suffix"
}

internal fun scopeReading(value: Double?, unit: String): String =
    if (unit == "Hz" && value != null && value >= 1e3) formatReading(value, unit)
    else formatValue(value, unit)

private fun panelValueParts(value: String): Pair<String, String> =
    value.substringBefore(' ') to value.substringAfter(' ', "")

@Composable
internal fun SegmentValue(
    value: String,
    color: Color,
    modifier: Modifier = Modifier,
    figureSize: TextUnit = 16.sp,
    unitSize: TextUnit = 9.sp,
) {
    val (number, unit) = panelValueParts(value)
    Row(
        modifier,
        horizontalArrangement = Arrangement.spacedBy(3.dp, Alignment.CenterHorizontally),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Text(
            number,
            Modifier.alignByBaseline(),
            color = color,
            fontSize = figureSize,
            lineHeight = figureSize,
            fontFamily = if (number == "–") PanelMono else PanelSegments,
            maxLines = 1,
            softWrap = false,
        )
        if (unit.isNotEmpty()) {
            Text(
                unit,
                Modifier.alignByBaseline(),
                color = lerp(color, ScopeColors.Text, 0.28f),
                fontSize = unitSize,
                lineHeight = unitSize,
                fontWeight = FontWeight.SemiBold,
                fontFamily = PanelMono,
                maxLines = 1,
                softWrap = false,
            )
        }
    }
}
