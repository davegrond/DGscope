package nl.dgscope.remote.panel

import nl.dgscope.remote.ChannelTrace
import nl.dgscope.remote.Frame
import nl.dgscope.remote.VdivLadder
import kotlin.math.PI
import kotlin.math.cos
import kotlin.math.hypot
import kotlin.math.sin

/** What the screen shows: the trace in time, its spectrum, or a math trace. */
enum class PlotView { Time, Spectrum, Math }

/** The three math traces, in the order the MATH key walks through them. */
enum class MathKind(val label: String) {
    Sum("CH1+CH2"),
    Difference("CH1−CH2"),
    Inverted("−CH1"),
}

/** A one-sided spectrum: amplitude in volts per bin, and the highest peak. */
class Spectrum(
    val amplitude: FloatArray,
    val binHz: Double,
    val peakHz: Double,
    val peak: Double,
) {
    /** The highest frequency that the sampled frame can show. */
    val maxHz: Double get() = binHz * (amplitude.size - 1)
}

/**
 * The spectrum of one channel from the frame that is already on screen. The
 * frame carries an envelope per column, so the middle of every column is the
 * signal. A Hann window keeps the side lobes low, and the largest power of two
 * that fits is transformed, with zeros to fill the block.
 */
fun spectrum(frame: Frame?, channel: Int, span: Double): Spectrum? {
    val trace = frame?.channels?.firstOrNull { it.channel == channel && it.available }
        ?: return null
    val points = trace.points
    if (points < 32 || span <= 0.0) return null
    // Never write past the transform block: a long frame uses its first
    // samples, not more than the block can hold.
    val count = minOf(points, 4096)
    var size = 1
    while (size < count) size = size shl 1
    if (size > 4096) size = 4096
    if (size < 32) return null

    val re = DoubleArray(size)
    val im = DoubleArray(size)
    var mean = 0.0
    for (i in 0 until count) mean += middle(trace, i)
    mean /= count
    var windowSum = 0.0
    for (i in 0 until count) {
        val window = 0.5 - 0.5 * cos(2.0 * PI * i / (count - 1))
        windowSum += window
        re[i] = (middle(trace, i) - mean) * window
    }
    if (windowSum <= 0.0) return null
    transform(re, im)

    val bins = size / 2
    val amplitude = FloatArray(bins)
    for (k in 1 until bins) {
        val value = 2.0 * hypot(re[k], im[k]) / windowSum
        amplitude[k] = value.toFloat()
    }
    val sampleRate = (points - 1) / span
    val binHz = sampleRate / size
    var peakIndex = 1
    for (k in 2 until bins) {
        if (amplitude[k] > amplitude[peakIndex]) peakIndex = k
    }
    return Spectrum(amplitude, binHz, peakIndex * binHz, amplitude[peakIndex].toDouble())
}

/** A math trace in volts, with the scale that fits it on the screen. */
class MathTrace(
    val values: FloatArray,
    val offset: Double,
    val vdiv: Double,
    val vpp: Double,
)

/** The selected math trace, at the resolution of the shorter channel. */
fun mathTrace(frame: Frame?, kind: MathKind): MathTrace? {
    val first = frame?.channels?.firstOrNull { it.channel == 1 && it.available } ?: return null
    val second = frame?.channels?.firstOrNull { it.channel == 2 && it.available }
    val count = if (kind == MathKind.Inverted) first.points
                else minOf(first.points, second?.points ?: return null)
    if (count < 2) return null
    val values = FloatArray(count)
    var low = Double.MAX_VALUE
    var high = -Double.MAX_VALUE
    for (i in 0 until count) {
        val a = middle(first, i)
        val value = when (kind) {
            MathKind.Sum -> a + middle(second!!, i)
            MathKind.Difference -> a - middle(second!!, i)
            MathKind.Inverted -> -a
        }
        values[i] = value.toFloat()
        if (value < low) low = value
        if (value > high) high = value
    }
    val span = high - low
    val vdiv = VdivLadder.firstOrNull { it >= span / 6.0 } ?: VdivLadder.last()
    return MathTrace(values, -(high + low) / 2.0, vdiv, span)
}

private fun middle(trace: ChannelTrace, index: Int): Double {
    val last = trace.points - 1
    val i = index.coerceIn(0, last)
    return (trace.low[i] + trace.high[i]) / 2.0 + trace.offset
}

// In-place radix-2 FFT. The size is a power of two.
private fun transform(re: DoubleArray, im: DoubleArray) {
    val n = re.size
    var j = 0
    for (i in 1 until n) {
        var bit = n shr 1
        while (j and bit != 0) {
            j = j xor bit
            bit = bit shr 1
        }
        j = j or bit
        if (i < j) {
            val tr = re[i]; re[i] = re[j]; re[j] = tr
            val ti = im[i]; im[i] = im[j]; im[j] = ti
        }
    }
    var length = 2
    while (length <= n) {
        val angle = -2.0 * PI / length
        val stepR = cos(angle)
        val stepI = sin(angle)
        var start = 0
        while (start < n) {
            var wr = 1.0
            var wi = 0.0
            for (k in 0 until length / 2) {
                val ur = re[start + k]
                val ui = im[start + k]
                val vr = re[start + k + length / 2] * wr - im[start + k + length / 2] * wi
                val vi = re[start + k + length / 2] * wi + im[start + k + length / 2] * wr
                re[start + k] = ur + vr
                im[start + k] = ui + vi
                re[start + k + length / 2] = ur - vr
                im[start + k + length / 2] = ui - vi
                val nextR = wr * stepR - wi * stepI
                wi = wr * stepI + wi * stepR
                wr = nextR
            }
            start += length
        }
        length = length shl 1
    }
}
