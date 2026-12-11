package nl.dgscope.remote.panel

import nl.dgscope.remote.ChannelTrace
import nl.dgscope.remote.Frame
import kotlin.math.roundToInt

/** Where the two marker lines sit, as a share of the plot width. */
class MarkerPlace(val a: Float, val b: Float)

/**
 * Auto place: the markers go one period apart on the chosen channel. The first
 * pair of crossings of the trigger level, in the trigger direction, wins. A
 * trace without two crossings falls back to the measured period, and with no
 * period either the markers stay away.
 */
fun autoPlaceMarkers(
    frame: Frame?,
    channel: Int,
    level: Double,
    rising: Boolean,
    period: Double,
    span: Double,
): MarkerPlace? {
    val trace = frame?.channels?.firstOrNull { it.channel == channel && it.available }
    if (trace != null && trace.points >= 4) {
        val count = trace.points
        var previous = valueAt(trace, 0)
        var first = -1
        for (i in 1 until count) {
            val value = valueAt(trace, i)
            val crossed = if (rising) previous < level && value >= level
                          else previous > level && value <= level
            if (crossed) {
                if (first >= 0 && i - first > 2)
                    return MarkerPlace(first.toFloat() / (count - 1), i.toFloat() / (count - 1))
                first = i
            }
            previous = value
        }
    }
    if (period > 0.0 && span > 0.0) {
        val width = (period / span).toFloat()
        if (width > 0.02f && width <= 1.0f) {
            val a = if (width > 0.95f) 0f else 0.02f
            return MarkerPlace(a, minOf(0.99f, a + width))
        }
    }
    return null
}

/** The middle of the envelope at one column, in volts. */
private fun valueAt(trace: ChannelTrace, index: Int): Double {
    val last = trace.points - 1
    if (last < 0) return 0.0
    val i = index.coerceIn(0, last)
    return (trace.low[i] + trace.high[i]) / 2.0 + trace.offset
}

/** The value of a trace at one share of the width, in volts, or null. */
fun traceValueAt(trace: ChannelTrace?, fraction: Float): Double? {
    if (trace == null || trace.points < 1) return null
    return valueAt(trace, (fraction.coerceIn(0f, 1f) * (trace.points - 1)).roundToInt())
}

/**
 * A finger is coarser than a sample column: a dragged marker snaps to the
 * nearest column of the chosen trace, so A and B sit on real samples.
 */
fun snapMarker(fraction: Float, trace: ChannelTrace?): Float {
    val clamped = fraction.coerceIn(0f, 1f)
    if (trace == null || trace.points < 2) return clamped
    val index = (clamped * (trace.points - 1)).roundToInt()
    return index.toFloat() / (trace.points - 1)
}

/** How far one channel moves between the two markers, in volts. */
fun markerDelta(frame: Frame?, channel: Int, markers: MarkerPlace): Double? {
    val trace = frame?.channels?.firstOrNull { it.channel == channel && it.available } ?: return null
    val a = traceValueAt(trace, markers.a) ?: return null
    val b = traceValueAt(trace, markers.b) ?: return null
    return b - a
}
