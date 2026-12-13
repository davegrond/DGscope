package nl.dgscope.remote.panel

import androidx.compose.foundation.Canvas
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.StrokeJoin
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import kotlin.math.PI
import kotlin.math.cos
import kotlin.math.sin

/** One outline icon: a set of polylines on the desktop's 16 by 16 grid. */
typealias Glyph = List<List<Offset>>

private fun line(vararg xy: Float): List<Offset> =
    xy.toList().chunked(2).map { Offset(it[0], it[1]) }

private fun circle(cx: Float, cy: Float, r: Float, steps: Int = 28): List<Offset> =
    (0..steps).map { i ->
        val a = 2.0 * PI * i / steps
        Offset(cx + r * cos(a).toFloat(), cy + r * sin(a).toFloat())
    }

private fun wave(x0: Float, x1: Float, y: Float, amp: Float, cycles: Float, steps: Int = 24): List<Offset> =
    (0..steps).map { i ->
        val t = i.toFloat() / steps
        Offset(x0 + (x1 - x0) * t, y - amp * sin(2.0 * PI * cycles * t).toFloat())
    }

private fun arc(cx: Float, cy: Float, r: Float, from: Float, to: Float, steps: Int = 24): List<Offset> =
    (0..steps).map { i ->
        val a = Math.toRadians((from + (to - from) * i / steps).toDouble())
        Offset(cx + r * cos(a).toFloat(), cy + r * sin(a).toFloat())
    }

/**
 * The line icons of the panel. They follow the desktop's scope icons: a 16 by
 * 16 grid, no fill and round ends, so both apps look like one product.
 */
object PanelIcons {
    val Scope: Glyph = listOf(
        line(1f, 3f, 15f, 3f, 15f, 13f, 1f, 13f, 1f, 3f),
        wave(3f, 13f, 8f, 2.5f, 1f),
    )
    val Dc: Glyph = listOf(
        line(2f, 6f, 14f, 6f), line(2f, 10f, 4f, 10f),
        line(7f, 10f, 9f, 10f), line(12f, 10f, 14f, 10f),
    )
    val Ac: Glyph = listOf(wave(1f, 15f, 8f, 4f, 1f))
    val Ohm: Glyph = listOf(
        line(2f, 13f, 6f, 13f), arc(8f, 8f, 5.3f, 112f, 428f), line(10f, 13f, 14f, 13f),
    )
    val Continuity: Glyph = listOf(
        circle(3f, 8f, 0.6f), arc(3f, 8f, 4f, -40f, 40f),
        arc(3f, 8f, 7f, -40f, 40f), arc(3f, 8f, 10f, -40f, 40f),
    )
    val Diode: Glyph = listOf(
        line(1f, 8f, 5f, 8f), line(5f, 4f, 11f, 8f, 5f, 12f, 5f, 4f),
        line(11f, 4f, 11f, 12f), line(11f, 8f, 15f, 8f),
    )
    val Capacitor: Glyph = listOf(
        line(1f, 8f, 6f, 8f), line(6f, 3f, 6f, 13f),
        line(10f, 3f, 10f, 13f), line(10f, 8f, 15f, 8f),
    )
    val Hold: Glyph = listOf(line(5f, 3f, 5f, 13f), line(11f, 3f, 11f, 13f))
    val Relative: Glyph = listOf(line(8f, 2f, 14f, 13f, 2f, 13f, 8f, 2f))
    val Plus: Glyph = listOf(line(3f, 8f, 13f, 8f), line(8f, 3f, 8f, 13f))
    val Minus: Glyph = listOf(line(3f, 8f, 13f, 8f))

    val Settings: Glyph = listOf(
        line(2f, 4f, 14f, 4f),
        line(2f, 8f, 14f, 8f),
        line(2f, 12f, 14f, 12f),
        line(6f, 2f, 6f, 6f),
        line(11f, 6f, 11f, 10f),
        line(5f, 10f, 5f, 14f),
    )

    /**
     * Autoscale: an A from segments, like the trigger digits. The segments
     * leave a small gap, so the letter reads as a display sign.
     */
    val Auto: Glyph = listOf(
        line(5f, 3.4f, 11f, 3.4f),
        line(4.4f, 4.2f, 4.4f, 7.8f),
        line(11.6f, 4.2f, 11.6f, 7.8f),
        line(5f, 8.6f, 11f, 8.6f),
        line(4.4f, 9.4f, 4.4f, 12.6f),
        line(11.6f, 9.4f, 11.6f, 12.6f),
    )

    val Start: Glyph = listOf(line(5f, 3f, 13f, 8f, 5f, 13f, 5f, 3f))

    val Stop: Glyph = listOf(line(4f, 4f, 12f, 4f, 12f, 12f, 4f, 12f, 4f, 4f))

    /** The power sign: a ring with a gap at the top and a stem through it. */
    val Power: Glyph = listOf(
        arc(8f, 9f, 5f, 300f, 600f),
        line(8f, 2f, 8f, 8f),
    )

    val Notes: Glyph = listOf(
        line(3f, 10.5f, 10.5f, 3f, 13f, 5.5f, 5.5f, 13f, 2f, 14f, 3f, 10.5f),
        line(8.5f, 5f, 11f, 7.5f),
        line(3f, 10.5f, 5.5f, 13f),
    )

    val Help: Glyph = listOf(
        circle(8f, 8f, 6f),
        line(5.9f, 6f, 6.4f, 4.7f, 8.1f, 4.3f, 9.6f, 4.8f, 10f, 6.2f, 8f, 8.2f, 8f, 9.1f),
        circle(8f, 11.4f, 0.3f),
    )

    val Single: Glyph = listOf(line(2f, 11f, 5f, 11f, 5f, 5f, 11f, 5f, 11f, 11f, 14f, 11f))

    val Norm: Glyph = listOf(
        line(
            1f, 12f, 3f, 12f, 3f, 5f, 5f, 5f, 5f, 12f, 7f, 12f, 7f, 5f,
            9f, 5f, 9f, 12f, 11f, 12f, 11f, 5f, 13f, 5f, 13f, 12f, 15f, 12f,
        ),
    )

    /**
     * Trigger source 1: a digital 1 from segments above the trigger flank.
     * The flank is the step that the scope triggers on.
     */
    val Trigger1: Glyph = listOf(
        line(10.4f, 1.2f, 10.4f, 8.2f),
        line(8.2f, 2.6f, 10.4f, 1.2f),
        line(1.5f, 14.2f, 5.2f, 14.2f, 5.2f, 10.4f, 14.5f, 10.4f),
    )

    /** Trigger source 2: a digital 2 from segments above the trigger flank. */
    val Trigger2: Glyph = listOf(
        line(5.6f, 1.2f, 10.4f, 1.2f, 10.4f, 4.7f, 5.6f, 4.7f, 5.6f, 8.2f, 10.4f, 8.2f),
        line(1.5f, 14.2f, 5.2f, 14.2f, 5.2f, 10.4f, 14.5f, 10.4f),
    )

    val Center: Glyph = listOf(
        line(8f, 2f, 8f, 14f),
        line(2f, 8f, 6f, 8f, 4f, 6f),
        line(6f, 8f, 4f, 10f),
        line(14f, 8f, 10f, 8f, 12f, 6f),
        line(10f, 8f, 12f, 10f),
    )

    val SlopeUp: Glyph = listOf(
        line(2f, 12f, 7f, 12f, 7f, 4f, 14f, 4f),
        line(10f, 7f, 14f, 4f, 10f, 1f),
    )

    val SlopeDown: Glyph = listOf(
        line(2f, 4f, 7f, 4f, 7f, 12f, 14f, 12f),
        line(10f, 9f, 14f, 12f, 10f, 15f),
    )

    /** A screen with a wave on it: the generator screen. */
    val Generator: Glyph = listOf(
        line(2f, 2f, 7f, 2f),
        line(9f, 2f, 14f, 2f),
        line(14f, 2f, 14f, 7f),
        line(14f, 9f, 14f, 14f),
        line(14f, 14f, 9f, 14f),
        line(7f, 14f, 2f, 14f),
        line(2f, 14f, 2f, 9f),
        line(2f, 7f, 2f, 2f),
        wave(4f, 12f, 8f, 2.2f, 1f),
    )

    val Marker: Glyph = listOf(
        line(4f, 1f, 4f, 4f),
        line(4f, 6f, 4f, 9f),
        line(4f, 11f, 4f, 14f),
        line(12f, 1f, 12f, 4f),
        line(12f, 6f, 12f, 9f),
        line(12f, 11f, 12f, 14f),
    )

    val Place: Glyph = listOf(
        circle(8f, 5.5f, 3.2f),
        line(8f, 8.7f, 8f, 14f),
    )

    val Fft: Glyph = listOf(
        line(2f, 14f, 14f, 14f),
        line(3f, 14f, 3f, 10f),
        line(6f, 14f, 6f, 7f),
        line(9f, 14f, 9f, 3f),
        line(12f, 14f, 12f, 8f),
    )

    val Math: Glyph = listOf(line(3f, 2f, 13f, 2f, 7f, 8f, 13f, 14f, 3f, 14f))

    /** An old fashioned meter: a needle over a half round scale. */
    val Dmm: Glyph = listOf(
        arc(8f, 10.5f, 5.6f, 180f, 360f),
        line(8f, 10.5f, 11.3f, 5.7f),
    )

    /** The chip of the internal meter, the same sign as the desktop toolbar. */
    val Virtual: Glyph = listOf(
        line(4f, 4f, 12f, 4f, 12f, 12f, 4f, 12f, 4f, 4f),
        line(7.75f, 7.75f, 8.25f, 7.75f, 8.25f, 8.25f, 7.75f, 8.25f, 7.75f, 7.75f),
        line(6.4f, 1.8f, 6.4f, 4f),
        line(9.6f, 1.8f, 9.6f, 4f),
        line(6.4f, 12f, 6.4f, 14.2f),
        line(9.6f, 12f, 9.6f, 14.2f),
        line(1.8f, 6.4f, 4f, 6.4f),
        line(1.8f, 9.6f, 4f, 9.6f),
        line(12f, 6.4f, 14.2f, 6.4f),
        line(12f, 9.6f, 14.2f, 9.6f),
    )

    val Persist: Glyph = listOf(
        line(1f, 11f, 3f, 7f, 5f, 12f, 7f, 7f, 9f, 11f),
        line(10.5f, 9f, 12f, 9f),
        line(13f, 8f, 14.5f, 8f),
    )

    val Average: Glyph = listOf(
        line(4f, 2f, 12f, 2f),
        line(2f, 7f, 14f, 7f),
        line(4f, 12f, 12f, 12f),
    )

    val History: Glyph = listOf(
        circle(8f, 8f, 5.5f),
        line(8f, 8f, 8f, 4.5f),
        line(8f, 8f, 11f, 9.5f),
    )

    /** A knob for the help page: a ring with a pointer. */
    val Knob: Glyph = listOf(
        circle(8f, 8f, 5.5f),
        line(8f, 8f, 10.6f, 4.8f),
    )

    /** A ruler for the measure key. */
    val Measure: Glyph = listOf(
        line(2f, 4f, 14f, 4f, 14f, 8f, 2f, 8f, 2f, 4f),
        line(5f, 4f, 5f, 6f),
        line(8f, 4f, 8f, 6.8f),
        line(11f, 4f, 11f, 6f),
    )

    /** A camera for the screenshot key. */
    val Shot: Glyph = listOf(
        line(2f, 5f, 14f, 5f, 14f, 14f, 2f, 14f, 2f, 5f),
        line(5.5f, 5f, 6.5f, 3f, 9.5f, 3f, 10.5f, 5f),
        circle(8f, 9.5f, 2.8f),
    )
}

/** Draws one glyph on a square canvas, scaled from its 16 by 16 grid. */
@Composable
fun PanelGlyph(
    strokes: Glyph,
    color: Color,
    modifier: Modifier = Modifier,
    strokeWidth: Dp = 1.6.dp,
) {
    Canvas(modifier) {
        if (size.minDimension <= 0f) return@Canvas
        val unit = size.minDimension / 16f
        val ox = (size.width - 16f * unit) / 2f
        val oy = (size.height - 16f * unit) / 2f
        val width = strokeWidth.toPx()
        for (points in strokes) {
            if (points.size < 2) continue
            val path = Path()
            points.forEachIndexed { index, point ->
                val x = ox + point.x * unit
                val y = oy + point.y * unit
                if (index == 0) path.moveTo(x, y) else path.lineTo(x, y)
            }
            drawPath(
                path,
                color,
                style = Stroke(width = width, cap = StrokeCap.Round, join = StrokeJoin.Round),
            )
        }
    }
}
