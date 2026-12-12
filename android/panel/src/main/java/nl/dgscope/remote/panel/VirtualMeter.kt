package nl.dgscope.remote.panel

import nl.dgscope.remote.ChannelSettings
import nl.dgscope.remote.ChannelTrace
import nl.dgscope.remote.DmmReading
import nl.dgscope.remote.Frame
import nl.dgscope.remote.GeneratorState
import nl.dgscope.remote.Instrument
import nl.dgscope.remote.MeterMode
import nl.dgscope.remote.ScopeCommands
import nl.dgscope.remote.Settings
import nl.dgscope.remote.TriggerSettings
import nl.dgscope.remote.VdivLadder
import org.json.JSONObject
import kotlin.math.PI
import kotlin.math.abs
import kotlin.math.sin
import kotlin.math.sqrt

private const val COLUMNS = 500
private const val BLOCK_VPP = 2.0
private const val BLOCK_HZ = 1000.0
private const val SINE_VPP = 1.0
private const val SINE_HZ = 500.0

/**
 * A meter made of code: a block of 2 Vpp on CH1 and a sine of 1 Vpp on CH2.
 * The knobs and the keys change this meter with the same commands as the real
 * one, so the whole panel can be tried without a server.
 */
class VirtualMeter : ScopeCommands {
    private var channels = listOf(
        ChannelSettings(1, true, 0.5, -1.0, "DC"),
        ChannelSettings(2, true, 0.5, 0.0, "DC"),
    )
    private var trigger = TriggerSettings(1, "rising", 1.0, "auto")
    private var timebase = 200e-6
    private var running = true
    private var pendingSingle = false
    private var seq = 0L
    private var mode = MeterMode.Scope
    private var dmmFunction = 0
    private var dmmAuto = true
    private var dmmHold = false
    private var dmmRel = false
    private var dmmSeq = 0L
    private var genShape = "SIN"
    private var genFrequency = 1000.0
    private var genDuty = 50.0
    private var genOutput = false
    private val coupledChannels = mutableSetOf<Int>()
    private val savedOffset = mutableMapOf<Int, Double>()

    val settings: Settings
        get() = Settings(channels, trigger, timebase, running, false)

    val measures: Map<Int, Map<String, Double>>
        get() = channels.filter { it.display }.associate { channel ->
            val c = channel.channel
            if (c in coupledChannels) {
                c to if (genOutput) mapOf(
                    "vpp" to 1.0,
                    "vrms" to generatorRms(genShape, genDuty),
                    "frequency" to genFrequency,
                    "period" to 1.0 / genFrequency,
                ) else mapOf(
                    "vpp" to 0.0,
                    "vrms" to 0.0,
                    "frequency" to 0.0,
                    "period" to 0.0,
                )
            } else {
                val hz = if (c == 1) BLOCK_HZ else SINE_HZ
                c to mapOf(
                    "vpp" to if (c == 1) BLOCK_VPP else SINE_VPP,
                    "vrms" to if (c == 1) BLOCK_VPP / sqrt(2.0) else SINE_VPP / (2.0 * sqrt(2.0)),
                    "frequency" to hz,
                    "period" to 1.0 / hz,
                )
            }
        }

    /** The DMM face of the test meter, so the mode screens work without a link. */
    val instrument: Instrument
        get() {
            val dmmValue = when (dmmFunction) {
                1 -> 0.7071
                2, 3 -> 1000.0
                4 -> 0.612
                5 -> 4.7e-6
                6, 7 -> 0.1234
                8 -> 1.2345
                9 -> 0.5000
                10, 11 -> 0.01234
                12 -> 21.5
                else -> 1.2345
            }
            val dmm = DmmReading(
                valid = true,
                function = dmmFunction,
                value = dmmValue,
                health = 0,
                secondary = if (dmmFunction == 1 || dmmFunction == 9) 1000.0 else Double.NaN,
                quantity = if (dmmFunction == 1 || dmmFunction == 9) 5 else 0,
                range = 2,
                autoRange = dmmAuto,
                hold = dmmHold,
                rel = dmmRel,
                seq = dmmSeq,
            )
            return Instrument(
                mode,
                dmm,
                GeneratorState(genShape, genFrequency, genDuty, genOutput),
            )
        }

    override fun command(op: String, arguments: JSONObject) {
        when (op) {
            "mode.set" -> {
                mode = when (arguments.optString("mode").lowercase()) {
                    "dmm" -> MeterMode.Dmm
                    "gen" -> MeterMode.Gen
                    else -> MeterMode.Scope
                }
            }
            "dmm.set" -> {
                if (arguments.has("function"))
                    dmmFunction = arguments.optInt("function", dmmFunction).coerceIn(0, 12)
                if (arguments.has("auto")) dmmAuto = arguments.optBoolean("auto", dmmAuto)
                if (arguments.has("hold")) dmmHold = arguments.optBoolean("hold", dmmHold)
                if (arguments.has("rel")) dmmRel = arguments.optBoolean("rel", dmmRel)
            }
            "generator.set" -> {
                if (arguments.has("shape")) {
                    val next = arguments.optString("shape").uppercase()
                    if (next in GeneratorShapes) genShape = next
                }
                if (arguments.has("frequency")) {
                    val hz = arguments.optDouble("frequency", genFrequency)
                    if (hz > 0.0) genFrequency = hz
                }
                if (arguments.has("duty")) {
                    val duty = arguments.optDouble("duty", genDuty)
                    if (duty in 0.0..100.0) genDuty = duty
                }
                if (arguments.has("output"))
                    genOutput = arguments.optBoolean("output", genOutput)
            }
            "run" -> running = true
            "stop" -> running = false
            "single" -> {
                pendingSingle = true
                running = true
            }
            "autoscale" -> autoscale()
            "center" -> {
                channels = channels.map { channel ->
                    copyOf(channel, offset = -midOf(channel.channel))
                }
                trigger = TriggerSettings(trigger.source, trigger.slope, midOf(trigger.source), trigger.sweep)
            }
            "channel.set" -> {
                val index = arguments.optInt("channel", 1)
                var next = channels.firstOrNull { it.channel == index } ?: return
                if (arguments.has("vdiv")) {
                    next = copyOf(next, vdiv = onLadder(arguments.optDouble("vdiv", next.vdiv)))
                }
                if (arguments.has("offset")) {
                    next = copyOf(next, offset = arguments.optDouble("offset", next.offset))
                }
                if (arguments.has("display")) {
                    next = copyOf(next, display = arguments.optBoolean("display", next.display))
                }
                channels = channels.map { if (it.channel == index) next else it }
            }
            "timebase.set" -> {
                val step = arguments.optDouble("s_div", 0.0)
                if (step > 0.0) timebase = step
            }
            "trigger.set" -> {
                trigger = TriggerSettings(
                    source = arguments.optInt("source", trigger.source),
                    slope = arguments.optString("slope", trigger.slope),
                    level = arguments.optDouble("level", trigger.level),
                    sweep = arguments.optString("sweep", trigger.sweep),
                )
            }
        }
    }

    /**
     * Hang a probe on the generator output, as the desktop virtual meter
     * does. The channel keeps its scale and gets an offset that centres the
     * 0..1 V output; uncoupling puts the old offset back.
     */
    fun setCoupled(channel: Int, on: Boolean) {
        if (channel != 1 && channel != 2) return
        if (on) {
            if (!coupledChannels.add(channel)) return
            val current = channels.firstOrNull { it.channel == channel } ?: return
            savedOffset[channel] = current.offset
            channels = channels.map {
                if (it.channel == channel) copyOf(it, offset = -0.5) else it
            }
        } else {
            if (!coupledChannels.remove(channel)) return
            val offset = savedOffset.remove(channel) ?: return
            channels = channels.map {
                if (it.channel == channel) copyOf(it, offset = offset) else it
            }
        }
    }

    /**
     * One frame from the current settings. The trigger point sits at the left
     * edge, so the level and the slope move the trace as on a real meter.
     */
    fun frame(): Frame {
        dmmSeq++
        val span = timebase * 10.0
        val dt = if (COLUMNS > 1) span / (COLUMNS - 1) else span
        val start = triggerTime()
        val traces = channels.filter { it.display }.map { channel ->
            val low = FloatArray(COLUMNS)
            val high = FloatArray(COLUMNS)
            for (i in 0 until COLUMNS) {
                var lo = Double.MAX_VALUE
                var hi = -Double.MAX_VALUE
                for (part in 0 until 4) {
                    val value = signal(channel.channel, start + (i + part / 4.0) * dt)
                    if (value < lo) lo = value
                    if (value > hi) hi = value
                }
                low[i] = lo.toFloat()
                high[i] = hi.toFloat()
            }
            ChannelTrace(channel.channel, true, channel.vdiv, channel.offset, low, high)
        }
        val frame = Frame(seq++, running, start, dt, traces)
        if (pendingSingle) {
            pendingSingle = false
            running = false
        }
        return frame
    }

    private fun signal(channel: Int, t: Double): Double {
        if (channel in coupledChannels)
            return if (genOutput) generatorWave(genShape, genDuty, genFrequency * t) else 0.0
        return if (channel == 1) {
            if ((t * BLOCK_HZ) % 1.0 < 0.5) BLOCK_VPP else 0.0
        } else {
            SINE_VPP / 2.0 * sin(2.0 * PI * SINE_HZ * t)
        }
    }

    private fun triggerTime(): Double {
        val source = trigger.source
        val level = trigger.level
        val rising = trigger.slope != "falling"
        val period = 1.0 / sourceHz(source)
        val step = period / 2000.0
        var previous = signal(source, 0.0)
        var t = step
        while (t <= period * 2.0) {
            val now = signal(source, t)
            if (rising && previous < level && now >= level) return t
            if (!rising && previous > level && now <= level) return t
            previous = now
            t += step
        }
        return 0.0
    }

    private fun autoscale() {
        channels = channels.map { channel ->
            val vpp = when {
                channel.channel in coupledChannels -> 1.0
                channel.channel == 1 -> BLOCK_VPP
                else -> SINE_VPP
            }
            val vdiv = VdivLadder.firstOrNull { it >= vpp / 6.0 } ?: VdivLadder.last()
            copyOf(channel, vdiv = vdiv, offset = -midOf(channel.channel))
        }
        running = true
    }

    private fun midOf(channel: Int): Double = when {
        channel in coupledChannels -> 0.5
        channel == 1 -> BLOCK_VPP / 2.0
        else -> 0.0
    }

    private fun sourceHz(channel: Int): Double = when {
        channel in coupledChannels -> genFrequency
        channel == 1 -> BLOCK_HZ
        else -> SINE_HZ
    }

    private fun onLadder(value: Double): Double {
        if (value <= 0.0) return 0.5
        return VdivLadder.minByOrNull { abs(it - value) } ?: value
    }

    private fun copyOf(
        channel: ChannelSettings,
        display: Boolean = channel.display,
        vdiv: Double = channel.vdiv,
        offset: Double = channel.offset,
    ) = ChannelSettings(channel.channel, display, vdiv, offset, channel.coupling)
}
