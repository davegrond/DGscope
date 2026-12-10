package nl.dgscope.remote

import org.json.JSONArray
import org.json.JSONObject
import java.util.Locale
import kotlin.math.abs
import kotlin.math.ln

/** One channel of a frame: the min/max envelope per plot column. */
class ChannelTrace(
    val channel: Int,
    val available: Boolean,
    val vdiv: Double,
    val offset: Double,
    val low: FloatArray,
    val high: FloatArray,
) {
    val points: Int get() = minOf(low.size, high.size)
}

class Frame(
    val seq: Long,
    val running: Boolean,
    val t0: Double,
    val dt: Double,
    val channels: List<ChannelTrace>,
) {
    /** Samples per second, from the time between two samples. */
    val sampleRate: Double get() = if (dt > 0.0) 1.0 / dt else 0.0
    val points: Int get() = channels.maxOfOrNull { it.points } ?: 0
}

class ChannelSettings(
    val channel: Int,
    val display: Boolean,
    val vdiv: Double,
    val offset: Double,
    val coupling: String,
)

class TriggerSettings(
    val source: Int,
    val slope: String,
    val level: Double,
    val sweep: String,
)

class Settings(
    val channels: List<ChannelSettings>,
    val trigger: TriggerSettings,
    val timebase: Double,
    val running: Boolean,
    val autoscaling: Boolean,
)

private fun floats(array: JSONArray?): FloatArray {
    if (array == null) return FloatArray(0)
    val out = FloatArray(array.length())
    for (i in out.indices) out[i] = array.optDouble(i, 0.0).toFloat()
    return out
}

fun parseSettings(json: JSONObject?): Settings {
    if (json == null) {
        return Settings(emptyList(), TriggerSettings(1, "rising", 0.0, "auto"), 0.0, false, false)
    }
    val channels = mutableListOf<ChannelSettings>()
    val list = json.optJSONArray("channels")
    if (list != null) {
        for (i in 0 until list.length()) {
            val ch = list.optJSONObject(i) ?: continue
            channels.add(
                ChannelSettings(
                    channel = ch.optInt("channel", i + 1),
                    display = ch.optBoolean("display", true),
                    vdiv = ch.optDouble("vdiv", 0.5),
                    offset = ch.optDouble("offset", 0.0),
                    coupling = ch.optString("coupling", "DC"),
                )
            )
        }
    }
    val trig = json.optJSONObject("trigger")
    return Settings(
        channels = channels,
        trigger = TriggerSettings(
            source = trig?.optInt("source", 1) ?: 1,
            slope = trig?.optString("slope", "rising") ?: "rising",
            level = trig?.optDouble("level", 0.0) ?: 0.0,
            sweep = trig?.optString("sweep", "auto") ?: "auto",
        ),
        timebase = json.optDouble("timebase", 0.0),
        running = json.optBoolean("running", false),
        autoscaling = json.optBoolean("autoscaling", false),
    )
}

fun parseFrame(json: JSONObject): Frame {
    val channels = mutableListOf<ChannelTrace>()
    val list = json.optJSONArray("channels")
    if (list != null) {
        for (i in 0 until list.length()) {
            val ch = list.optJSONObject(i) ?: continue
            channels.add(
                ChannelTrace(
                    channel = ch.optInt("ch", i + 1),
                    available = ch.optBoolean("available", false),
                    vdiv = ch.optDouble("vdiv", 0.5),
                    offset = ch.optDouble("offset", 0.0),
                    low = floats(ch.optJSONArray("min")),
                    high = floats(ch.optJSONArray("max")),
                )
            )
        }
    }
    return Frame(
        seq = json.optLong("seq", 0),
        running = json.optBoolean("running", false),
        t0 = json.optDouble("t0", 0.0),
        dt = json.optDouble("dt", 0.0),
        channels = channels,
    )
}

fun parseMeasurements(json: JSONObject): Map<String, Double> {
    val out = mutableMapOf<String, Double>()
    val values = json.optJSONObject("values") ?: return out
    for (key in values.keys()) {
        val value = values.optDouble(key, Double.NaN)
        if (!value.isNaN()) out[key] = value
    }
    return out
}

private fun prefix(abs: Double): Pair<Double, String> = when {
    abs == 0.0 -> 1.0 to ""
    abs >= 1.0 -> 1.0 to ""
    abs >= 1e-3 -> 1e3 to "m"
    abs >= 1e-6 -> 1e6 to "µ"
    else -> 1e9 to "n"
}

/** A value with an SI prefix, like the desktop readouts. */
fun formatValue(value: Double?, unit: String): String {
    if (value == null || value.isNaN() || value.isInfinite()) return "–"
    val abs = abs(value)
    val (factor, prefix) = prefix(abs)
    val scaled = value * factor
    val digits = when {
        abs == 0.0 -> 0
        abs >= 100 -> 0
        abs >= 10 -> 1
        else -> 2
    }
    return String.format(Locale.US, "%.${digits}f %s%s", scaled, prefix, unit)
}

/** A time per division, from 10 ns to 20 s. */
fun formatTime(seconds: Double?): String {
    if (seconds == null || seconds <= 0.0 || seconds.isNaN()) return "–"
    return formatValue(seconds, "s/div")
}

/** The sample rate in the header, e.g. 10.0 kS/s. */
fun formatSampleRate(rate: Double): String {
    if (rate <= 0.0 || rate.isNaN()) return "–"
    if (rate >= 1e6) return String.format(Locale.US, "%.1f MS/s", rate / 1e6)
    if (rate >= 1e3) return String.format(Locale.US, "%.1f kS/s", rate / 1e3)
    return String.format(Locale.US, "%.0f S/s", rate)
}

/** The number of points in the header, e.g. 3.20 kpts. */
fun formatPoints(count: Int): String {
    if (count <= 0) return "–"
    if (count >= 1000) return String.format(Locale.US, "%.2f kpts", count / 1000.0)
    return "$count pts"
}

/** Duty in percent, without a prefix. */
fun formatPercent(value: Double?): String {
    if (value == null || value.isNaN()) return "–"
    return String.format(Locale.US, "%.1f %%", value)
}

/** A count of divisions or a small step, e.g. 0.02 for a fifth of a division. */
fun formatDivisions(value: Double?): String {
    if (value == null || value.isNaN()) return "–"
    return String.format(Locale.US, "%.2f div", value)
}

/** The steps the meter knows for volts per division. */
val VdivLadder = listOf(
    0.001, 0.002, 0.005, 0.01, 0.02, 0.05, 0.1, 0.2, 0.5, 1.0, 2.0, 5.0, 10.0,
)

/** The steps the meter knows for time per division, 10 ns to 20 s. */
val TimeLadder = listOf(
    10e-9, 20e-9, 50e-9, 100e-9, 200e-9, 500e-9,
    1e-6, 2e-6, 5e-6, 10e-6, 20e-6, 50e-6,
    100e-6, 200e-6, 500e-6,
    1e-3, 2e-3, 5e-3, 10e-3, 20e-3, 50e-3,
    100e-3, 200e-3, 500e-3,
    1.0, 2.0, 5.0, 10.0, 20.0,
)

/** Steps to the next value on the ladder near [current]. */
fun ladderStep(current: Double, direction: Int, ladder: List<Double>): Double {
    if (ladder.isEmpty()) return current
    if (current <= 0.0) return ladder.first()
    var index = 0
    var best = Double.MAX_VALUE
    ladder.forEachIndexed { i, value ->
        val distance = abs(ln(value / current))
        if (distance < best) {
            best = distance
            index = i
        }
    }
    return ladder[(index + direction).coerceIn(0, ladder.lastIndex)]
}

/** The trigger sweep as the meter shows it. */
fun formatSweep(sweep: String): String = when (sweep.lowercase()) {
    "normal" -> "NORM"
    "single" -> "SINGLE"
    else -> "AUTO"
}
