package nl.dgscope.remote.panel

import nl.dgscope.remote.ChannelSettings
import nl.dgscope.remote.ChannelTrace
import nl.dgscope.remote.Frame
import nl.dgscope.remote.Settings
import nl.dgscope.remote.TriggerSettings
import kotlin.math.PI
import kotlin.math.sin

private const val DEMO_COLUMNS = 500
private const val DEMO_SPAN = 0.002
private const val DEMO_VDIV = 0.5

/**
 * A block on CH1 and a sine on CH2, made in the app itself, so the panel can be
 * tried without a meter or a server. The shape matches a real frame: one
 * min/max envelope per plot column.
 */
fun demoFrame(seq: Long): Frame {
    val dt = DEMO_SPAN / (DEMO_COLUMNS - 1)
    val low1 = FloatArray(DEMO_COLUMNS)
    val high1 = FloatArray(DEMO_COLUMNS)
    val low2 = FloatArray(DEMO_COLUMNS)
    val high2 = FloatArray(DEMO_COLUMNS)
    for (i in 0 until DEMO_COLUMNS) {
        val t = i * dt
        val block = if ((t / 0.001) % 1.0 < 0.5) 1.0 else 0.0
        low1[i] = block.toFloat()
        high1[i] = block.toFloat()
        val sine = 0.5 * sin(2.0 * PI * 500.0 * t)
        low2[i] = sine.toFloat()
        high2[i] = sine.toFloat()
    }
    return Frame(
        seq = seq,
        running = true,
        t0 = 0.0,
        dt = dt,
        channels = listOf(
            ChannelTrace(1, true, DEMO_VDIV, 0.0, low1, high1),
            ChannelTrace(2, true, DEMO_VDIV, 0.0, low2, high2),
        ),
    )
}

/** The settings that belong to [demoFrame]. */
fun demoSettings(): Settings = Settings(
    channels = listOf(
        ChannelSettings(1, true, DEMO_VDIV, 0.0, "DC"),
        ChannelSettings(2, true, DEMO_VDIV, 0.0, "DC"),
    ),
    trigger = TriggerSettings(1, "rising", 0.5, "auto"),
    timebase = DEMO_SPAN / 10.0,
    running = true,
    autoscaling = false,
)

/** The measurements that belong to [demoFrame]. */
fun demoMeasures(): Map<Int, Map<String, Double>> = mapOf(
    1 to mapOf("vpp" to 1.0, "vrms" to 0.7071, "frequency" to 1000.0, "period" to 0.001),
    2 to mapOf("vpp" to 1.0, "vrms" to 0.3536, "frequency" to 500.0, "period" to 0.002),
)
