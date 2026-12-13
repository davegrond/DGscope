package nl.dgscope.remote

import android.os.Handler
import android.os.Looper
import okhttp3.OkHttpClient
import okhttp3.Request
import okhttp3.Response
import okhttp3.WebSocket
import okhttp3.WebSocketListener
import org.json.JSONArray
import org.json.JSONObject
import java.util.concurrent.TimeUnit
import kotlin.math.min

/**
 * The phone side of DGscope's remote API. The server has no password, so the
 * address is all it takes to open one socket for frames, settings and
 * measurements. Every callback runs on the main thread, so the screens write
 * their state directly.
 *
 * A lost socket brings itself back: the client remembers the host and tries
 * again with a growing wait.
 */
class RemoteClient(private val listener: Listener) : ScopeCommands {

    interface Listener {
        fun onWelcome(settings: Settings)
        fun onFrame(frame: Frame)
        fun onSettings(settings: Settings)
        fun onInstrument(instrument: Instrument) {}
        fun onMeasurements(channel: Int, values: Map<String, Double>)
        fun onAck(ok: Boolean, message: String?)
        fun onStatus(text: String, connected: Boolean)
    }

    private val main = Handler(Looper.getMainLooper())
    private val streaming = OkHttpClient.Builder()
        .connectTimeout(5, TimeUnit.SECONDS)
        .readTimeout(0, TimeUnit.MILLISECONDS)
        // A silent network loss leaves the socket open without a read timeout.
        // A ping every five seconds makes the client notice and report it.
        .pingInterval(5, TimeUnit.SECONDS)
        .build()

    private var socket: WebSocket? = null
    private var nextId = 1L

    private var host = ""
    private var wanted = false
    private var attempt = 0
    private var leaseUntil = 0L

    /** Starts the session on the address that was typed or scanned. */
    fun start(host: String) {
        this.host = host.trim()
        this.wanted = true
        this.attempt = 0
        connect()
    }

    private fun connect() {
        closeSocket()
        val base = baseUrl(host).replaceFirst("http", "ws")
        val request = Request.Builder().url("$base/api/v1/ws").build()
        report("connecting…", false)
        socket = streaming.newWebSocket(request, object : WebSocketListener() {
            override fun onOpen(webSocket: WebSocket, response: Response) {
                attempt = 0
                val hello = JSONObject()
                    .put("type", "hello")
                    .put("client", "android")
                    .put("proto", 1)
                webSocket.send(hello.toString())
            }

            override fun onMessage(webSocket: WebSocket, text: String) {
                handle(text)
            }

            override fun onFailure(webSocket: WebSocket, t: Throwable, response: Response?) {
                socket = null
                report("Connection lost.", false)
                scheduleReconnect()
            }

            override fun onClosed(webSocket: WebSocket, code: Int, reason: String) {
                socket = null
                report("idle", false)
                scheduleReconnect()
            }
        })
    }

    /** Waits longer after every miss, up to fifteen seconds. */
    private fun scheduleReconnect() {
        if (!wanted)
            return
        attempt = min(attempt + 1, 4)
        val delay = 1000L * min(15, 1 shl attempt)
        main.postDelayed({
            if (wanted && socket == null) {
                connect()
            }
        }, delay)
    }

    /** Sends one write or read op; the reply arrives as an ack. */
    override fun command(op: String, arguments: JSONObject) {
        takeLease()
        val body = JSONObject()
            .put("type", "cmd")
            .put("id", nextId++)
            .put("op", op)
            .put("arguments", arguments)
        socket?.send(body.toString())
    }

    /**
     * Holds the write lease while the user works the buttons. Without it the
     * PC wins every write, because the newest writer wins.
     */
    private fun takeLease() {
        val now = System.currentTimeMillis()
        if (now < leaseUntil)
            return
        leaseUntil = now + 2500
        val body = JSONObject()
            .put("type", "cmd")
            .put("id", nextId++)
            .put("op", "lease.take")
            .put("arguments", JSONObject())
        socket?.send(body.toString())
    }

    fun stop() {
        wanted = false
        closeSocket()
    }

    private fun closeSocket() {
        socket?.close(1000, "bye")
        socket = null
    }

    private fun handle(text: String) {
        val message = runCatching { JSONObject(text) }.getOrNull() ?: return
        when (message.optString("type")) {
            "welcome" -> {
                val settings = parseSettings(message.optJSONObject("settings"))
                parseInstrument(message.optJSONObject("instrument"))?.let { instrument ->
                    main.post { listener.onInstrument(instrument) }
                }
                main.post { listener.onWelcome(settings) }
                report("connected", true)
                val streams = JSONArray().put("frame").put("state").put("meas")
                val sub = JSONObject()
                    .put("type", "sub")
                    .put("streams", streams)
                    .put("fps", 40)
                    .put("columns", 500)
                socket?.send(sub.toString())
            }

            "frame" -> {
                val frame = parseFrame(message)
                main.post { listener.onFrame(frame) }
            }

            "state" -> {
                val settings = parseSettings(message.optJSONObject("settings"))
                parseInstrument(message.optJSONObject("instrument"))?.let { instrument ->
                    main.post { listener.onInstrument(instrument) }
                }
                main.post { listener.onSettings(settings) }
            }

            "instrument" -> {
                parseInstrument(message.optJSONObject("instrument"))?.let { instrument ->
                    main.post { listener.onInstrument(instrument) }
                }
            }

            "meas" -> {
                val channel = message.optInt("channel", 1)
                val values = parseMeasurements(message)
                main.post { listener.onMeasurements(channel, values) }
            }

            "ack" -> {
                val ok = message.optBoolean("ok", false)
                val error = message.optJSONObject("error")
                val text = error?.optString("message") ?: error?.optString("code")
                main.post { listener.onAck(ok, text) }
            }

            "error" -> report("Server: " + message.optString("code", "error"), false)
        }
    }

    private fun report(text: String, connected: Boolean) {
        main.post { listener.onStatus(text, connected) }
    }

    private fun baseUrl(host: String): String {
        var base = host.trim()
        if (!base.startsWith("http")) base = "http://$base"
        return base.trimEnd('/')
    }
}
