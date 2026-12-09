package nl.dgscope.remote

import org.json.JSONArray
import org.json.JSONObject
import java.util.Locale
import kotlin.math.abs

/** One channel of a frame: the min/max envelope per plot column. */
class ChannelTrace(
    val channel: Int,
    val available: Boolean,
    val vdiv: Double,
    val offset: Double,
    val low: FloatArray,
    val high: FloatArray,
)

class Frame(
    val seq: Long,
    val running: Boolean,
    val t0: Double,
    val dt: Double,
    val channels: List<ChannelTrace>,
)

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
)

private fun floats(array: JSONArray?): FloatArray {
    if (array == null) return FloatArray(0)
    val out = FloatArray(array.length())
    for (i in out.indices) out[i] = array.optDouble(i, 0.0).toFloat()
    return out
}

fun parseSettings(json: JSONObject?): Settings {
    if (json == null) {
        return Settings(emptyList(), TriggerSettings(1, "rising", 0.0, "auto"), 0.0, false)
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

/** A value with a unit and an SI prefix, like the desktop readouts. */
fun formatValue(value: Double?, unit: String): String {
    if (value == null || value.isNaN() || value.isInfinite()) return "–"
    val abs = abs(value)
    return when {
        abs == 0.0 -> "0 " + unit
        abs >= 1.0 -> String.format(Locale.US, "%.3f %s", value, unit)
        abs >= 1e-3 -> String.format(Locale.US, "%.2f m%s", value * 1e3, unit)
        abs >= 1e-6 -> String.format(Locale.US, "%.1f µ%s", value * 1e6, unit)
        else -> String.format(Locale.US, "%.1f n%s", value * 1e9, unit)
    }
}

fun formatTime(seconds: Double?): String {
    if (seconds == null || seconds <= 0.0 || seconds.isNaN()) return "–"
    return when {
        seconds >= 1.0 -> String.format(Locale.US, "%.0f s/div", seconds)
        seconds >= 1e-3 -> String.format(Locale.US, "%.1f ms/div", seconds * 1e3)
        seconds >= 1e-6 -> String.format(Locale.US, "%.1f µs/div", seconds * 1e6)
        else -> String.format(Locale.US, "%.0f ns/div", seconds * 1e9)
    }
}
