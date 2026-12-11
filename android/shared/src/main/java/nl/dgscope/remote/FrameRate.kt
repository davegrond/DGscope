package nl.dgscope.remote

import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue

/**
 * Two frame rates for the readout: the frames the meter makes and the frames
 * that reach the app. The meter numbers its frames, so a jump in that number
 * is a frame the app did not get. The two numbers tell a slow meter from a
 * slow link.
 *
 * Both are NaN until one full second is measured, and again after a silence.
 */
class FrameRate {
    /** New frames per second at the meter. */
    var source by mutableStateOf(Double.NaN)
        private set

    /** Frame messages per second that reached the app. */
    var received by mutableStateOf(Double.NaN)
        private set

    private var active = false
    private var windowMs = 0L
    private var lastFrameMs = 0L
    private var firstSeq = 0L
    private var lastSeq = 0L
    private var frames = 0

    /** Adds one frame; [seq] is the meter's frame number, [nowMs] a steady clock. */
    fun add(seq: Long, nowMs: Long) {
        lastFrameMs = nowMs
        // A new session, a wrap or a long gap starts a fresh window: the old
        // frame number would make the first rate wrong.
        if (!active || seq < lastSeq || nowMs - windowMs >= 2000) {
            start(seq, nowMs)
            return
        }
        lastSeq = seq
        frames++
        val elapsed = nowMs - windowMs
        if (elapsed < 1000)
            return
        source = (seq - firstSeq) * 1000.0 / elapsed
        received = frames * 1000.0 / elapsed
        start(seq, nowMs)
    }

    /** Shows a dash when no frame came in for a while, so a dead link does not lie. */
    fun tick(nowMs: Long) {
        if (active && nowMs - lastFrameMs > 1500)
            clear()
    }

    fun clear() {
        source = Double.NaN
        received = Double.NaN
        active = false
        windowMs = 0L
        lastFrameMs = 0L
        firstSeq = 0L
        lastSeq = 0L
        frames = 0
    }

    private fun start(seq: Long, nowMs: Long) {
        active = true
        windowMs = nowMs
        firstSeq = seq
        lastSeq = seq
        frames = 0
    }
}
