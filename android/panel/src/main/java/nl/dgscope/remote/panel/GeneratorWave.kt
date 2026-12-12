package nl.dgscope.remote.panel

import kotlin.math.PI
import kotlin.math.abs
import kotlin.math.sin
import kotlin.math.sqrt

/** The six shapes the meter's generator knows, in key order. */
val GeneratorShapes = listOf("SIN", "SQU", "TRI", "HALF", "POS", "RAMP")

/**
 * One cycle of the generator wave at [phase], from 0 to 1. The preview and the
 * virtual meter use the same function, so the picture and the trace agree.
 */
fun generatorWave(shape: String?, duty: Double, phase: Double): Double {
    val p = ((phase % 1.0) + 1.0) % 1.0
    val share = (duty / 100.0).coerceIn(0.01, 0.99)
    return when (shape) {
        "SQU" -> if (p < share) 1.0 else 0.0
        "TRI" -> 1.0 - abs(2.0 * p - 1.0)
        "HALF" -> maxOf(0.0, sin(2.0 * PI * p))
        "POS" -> 0.5 + 0.5 * sin(2.0 * PI * p)
        "RAMP" -> p
        else -> 0.5 + 0.5 * sin(2.0 * PI * p)
    }
}

/** The RMS of one cycle of [shape], for the readout of a coupled channel. */
fun generatorRms(shape: String?, duty: Double): Double {
    val steps = 720
    var sum = 0.0
    for (i in 0 until steps) {
        val value = generatorWave(shape, duty, i.toDouble() / steps)
        sum += value * value
    }
    return sqrt(sum / steps)
}
