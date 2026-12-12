package nl.dgscope.remote.panel

import android.os.SystemClock
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import kotlinx.coroutines.delay
import nl.dgscope.remote.FrameRate
import nl.dgscope.remote.RemoteClient
import nl.dgscope.remote.RemoteState

/**
 * VIRTUAL runs a meter made by the app itself: a block on CH1 and a sine on CH2.
 * The same knobs and keys drive it, so the panel works without a link.
 */
@Composable
fun PanelTestSource(
    testOn: Boolean,
    inBackground: Boolean,
    meter: VirtualMeter,
    client: RemoteClient,
    host: String,
    state: RemoteState,
    history: FrameHistory,
    rate: FrameRate,
) {
    LaunchedEffect(testOn) {
        if (testOn) {
            client.stop()
            state.frame = null
            rate.clear()
            state.settings = meter.settings
            state.measures = meter.measures
            state.instrument = meter.instrument
        } else {
            rate.clear()
            if (host.isNotEmpty()) client.start(host)
        }
    }

    LaunchedEffect(testOn, inBackground) {
        if (!testOn || inBackground) return@LaunchedEffect
        while (true) {
            state.settings = meter.settings
            val frame = meter.frame()
            state.frame = frame
            history.push(frame)
            rate.add(frame.seq, SystemClock.elapsedRealtime())
            state.measures = meter.measures
            state.instrument = meter.instrument
            delay(100)
        }
    }
}
