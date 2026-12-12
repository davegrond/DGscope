package nl.dgscope.remote.panel

import nl.dgscope.remote.ChannelTrace
import nl.dgscope.remote.Frame

/** One frame of the history, and the time between it and the newest frame. */
class BackView(val frame: Frame, val age: Double)

/**
 * The frames that the link sent, kept by reference. A frame never changes after
 * it arrives, so the last seconds cost no copying. The ring stops taking frames
 * while the plot rolls back, so the point the finger found stays put.
 */
class FrameHistory(private val limit: Int = 80) {
    private val items = ArrayDeque<Frame>()

    /** When true, new frames are not kept, so the history stands still. */
    var hold: Boolean = false

    val size: Int get() = items.size

    fun push(frame: Frame?) {
        if (frame == null || hold) return
        items.addLast(frame)
        while (items.size > limit) items.removeFirst()
    }

    fun newest(): Frame? = items.lastOrNull()

    /** The frame [back] steps before the newest one; 0 is the newest. */
    fun at(back: Int): Frame? {
        if (items.isEmpty()) return null
        val index = items.size - 1 - back.coerceIn(0, items.size - 1)
        return items.getOrNull(index)
    }
}

/**
 * A fading line of an earlier sweep. The values are volts with the offset
 * already added, the same way the plot draws the live trace.
 */
class Ghost(val values: FloatArray, val vdiv: Float)

/** The last sweeps of the chosen channel, for the nabeeld (persist) view. */
class GhostRing(private val limit: Int = 8) {
    private val items = ArrayDeque<Ghost>()

    fun clear() = items.clear()

    fun push(trace: ChannelTrace?) {
        if (trace == null || trace.points < 2) return
        val points = trace.points
        val values = FloatArray(points)
        for (i in 0 until points)
            values[i] = (trace.low[i] + trace.high[i]) / 2f + trace.offset.toFloat()
        items.addLast(Ghost(values, trace.vdiv.toFloat()))
        while (items.size > limit) items.removeFirst()
    }

    /** Walks the sweeps from old to new, with a stronger line for a newer one. */
    fun each(block: (Ghost, Float) -> Unit) {
        val count = items.size
        items.forEachIndexed { index, ghost ->
            block(ghost, 0.12f + 0.33f * (index + 1) / count)
        }
    }
}

/**
 * An exponential average of the chosen trace: every sweep moves the line one
 * [weight]-th of the way to the new values. Noise cancels out without the jump
 * that a block average gives.
 */
class SweepAverage {
    private var values: FloatArray? = null
    var sweeps: Int = 0
        private set

    fun add(trace: ChannelTrace?, weight: Int): FloatArray? {
        if (trace == null || trace.points < 2) return values
        val points = trace.points
        var line = values
        if (line == null || line.size != points) {
            line = FloatArray(points)
            for (i in 0 until points) line[i] = middleOf(trace, i)
            values = line
            sweeps = 1
            return line
        }
        val step = 1f / weight.coerceIn(1, 256)
        for (i in 0 until points) line[i] += (middleOf(trace, i) - line[i]) * step
        sweeps++
        return line
    }

    private fun middleOf(trace: ChannelTrace, index: Int): Float {
        val i = index.coerceIn(0, trace.points - 1)
        return (trace.low[i] + trace.high[i]) / 2f + trace.offset.toFloat()
    }
}
