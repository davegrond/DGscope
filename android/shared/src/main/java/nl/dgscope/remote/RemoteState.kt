package nl.dgscope.remote

import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue

/** What the screens show. The client writes it on the main thread. */
class RemoteState {
    var status by mutableStateOf("idle")
    var connected by mutableStateOf(false)
    var settings by mutableStateOf<Settings?>(null)
    var frame by mutableStateOf<Frame?>(null)
    var measures by mutableStateOf<Map<Int, Map<String, Double>>>(emptyMap())
    var instrument by mutableStateOf<Instrument?>(null)
    var message by mutableStateOf<String?>(null)
    var notice by mutableStateOf<String?>(null) // short "done" line for a button
}
