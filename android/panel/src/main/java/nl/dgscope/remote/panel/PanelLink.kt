package nl.dgscope.remote.panel

import android.app.Activity
import android.os.SystemClock
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.ui.platform.LocalContext
import androidx.lifecycle.Lifecycle
import androidx.lifecycle.LifecycleEventObserver
import androidx.lifecycle.LifecycleOwner
import kotlinx.coroutines.delay
import nl.dgscope.remote.FrameRate
import nl.dgscope.remote.RemoteClient

/**
 * Opens the link at launch and again when the app returns, and closes it when
 * the app leaves the screen. The stream belongs to the screen: a phone that
 * lies down must not pull frames or keep a socket open. Returns true while the
 * app is in the background.
 */
@Composable
fun rememberPanelLink(
    client: RemoteClient,
    host: String,
    testOn: Boolean,
    rate: FrameRate,
): Boolean {
    val activity = LocalContext.current as? Activity
    val testNow = rememberUpdatedState(testOn)
    val hostNow = rememberUpdatedState(host)
    val leftApp = remember { mutableStateOf(false) }

    LaunchedEffect(Unit) { if (host.isNotEmpty()) client.start(host) }

    DisposableEffect(Unit) { onDispose { client.stop() } }

    val lifecycle = (activity as? LifecycleOwner)?.lifecycle
    DisposableEffect(lifecycle) {
        val observer = LifecycleEventObserver { _, event ->
            when (event) {
                Lifecycle.Event.ON_STOP -> {
                    leftApp.value = true
                    client.stop()
                    rate.clear()
                }
                Lifecycle.Event.ON_START -> if (leftApp.value) {
                    leftApp.value = false
                    if (!testNow.value && hostNow.value.isNotEmpty())
                        client.start(hostNow.value)
                }
                else -> Unit
            }
        }
        lifecycle?.addObserver(observer)
        onDispose { lifecycle?.removeObserver(observer) }
    }

    // A link that stopped sending must not keep its last good numbers on
    // screen: the readout falls back to a dash after a short silence.
    LaunchedEffect(leftApp.value) {
        if (leftApp.value) return@LaunchedEffect
        while (true) {
            delay(1000)
            rate.tick(SystemClock.elapsedRealtime())
        }
    }

    return leftApp.value
}
