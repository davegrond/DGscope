package nl.dgscope.remote.panel

import android.os.SystemClock
import androidx.compose.runtime.Composable
import androidx.compose.runtime.remember
import nl.dgscope.remote.Frame
import nl.dgscope.remote.FrameRate
import nl.dgscope.remote.Instrument
import nl.dgscope.remote.RemoteClient
import nl.dgscope.remote.RemoteState
import nl.dgscope.remote.Settings

/**
 * The link to the PC. Frames feed the state, the history and the frame rate;
 * a lost socket comes back on its own, so the screen needs no timer of its own.
 */
@Composable
fun rememberPanelClient(
    state: RemoteState,
    history: FrameHistory,
    rate: FrameRate,
): RemoteClient = remember {
    RemoteClient(object : RemoteClient.Listener {
        override fun onWelcome(settings: Settings) {
            state.settings = settings
        }

        override fun onFrame(frame: Frame) {
            state.frame = frame
            history.push(frame)
            rate.add(frame.seq, SystemClock.elapsedRealtime())
        }

        override fun onSettings(settings: Settings) {
            state.settings = settings
        }

        override fun onInstrument(instrument: Instrument) {
            state.instrument = instrument
        }

        override fun onMeasurements(channel: Int, values: Map<String, Double>) {
            state.measures = state.measures.toMutableMap().apply { put(channel, values) }
        }

        override fun onAck(ok: Boolean, message: String?) {
            state.message = if (ok) null else (message ?: "Command refused.")
        }

        override fun onStatus(text: String, connected: Boolean) {
            state.status = text
            state.connected = connected
        }
    })
}
