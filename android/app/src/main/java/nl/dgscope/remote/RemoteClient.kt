package nl.dgscope.remote

import android.os.Handler
import android.os.Looper
import okhttp3.Call
import okhttp3.Callback
import okhttp3.MediaType.Companion.toMediaType
import okhttp3.OkHttpClient
import okhttp3.Request
import okhttp3.RequestBody.Companion.toRequestBody
import okhttp3.Response
import okhttp3.WebSocket
import okhttp3.WebSocketListener
import org.json.JSONArray
import org.json.JSONObject
import java.io.IOException
import java.net.URLEncoder
import java.util.concurrent.TimeUnit
import kotlin.math.min

/**
 * The phone side of DGscope's remote API. It pairs once (a code when the PC
 * asks for one, nothing at all on an open server), keeps the token, and opens
 * one socket for frames, settings and measurements. Every callback runs on the
 * main thread, so the screens write their state directly.
 *
 * A lost socket brings itself back: the client remembers the host and tries
 * again with a growing wait.
 */
class RemoteClient(private val listener: Listener) {

    interface Listener {
        fun onPaired(token: String)
        fun onWelcome(settings: Settings)
        fun onFrame(frame: Frame)
        fun onSettings(settings: Settings)
        fun onMeasurements(channel: Int, values: Map<String, Double>)
        fun onAck(ok: Boolean, message: String?)
        fun onStatus(text: String, connected: Boolean)
    }

    private val main = Handler(Looper.getMainLooper())
    private val http = OkHttpClient.Builder()
        .connectTimeout(5, TimeUnit.SECONDS)
        .readTimeout(15, TimeUnit.SECONDS)
        .build()
    private val streaming = OkHttpClient.Builder()
        .connectTimeout(5, TimeUnit.SECONDS)
        .readTimeout(0, TimeUnit.MILLISECONDS)
        .build()

    private var socket: WebSocket? = null
    private var nextId = 1L
    private val json = "application/json; charset=utf-8".toMediaType()

    private var host = ""
    private var code = ""
    private var token = ""
    private var wanted = false
    private var attempt = 0
    private var leaseUntil = 0L

    /**
     * Starts the session. A saved token connects at once; without one the
     * client asks the server for it, with the code when there is one.
     */
    fun start(host: String, code: String, token: String) {
        this.host = host.trim()
        this.code = code.trim()
        this.token = token
        this.wanted = true
        this.attempt = 0
        if (this.token.isNotEmpty()) connect() else pair()
    }

    /** Pairs for a token and connects as soon as it arrives. */
    private fun pair() {
        val body = JSONObject().put("code", code).toString().toRequestBody(json)
        val request = Request.Builder()
            .url(baseUrl(host) + "/api/v1/pair")
            .post(body)
            .build()
        report("pairing…", false)
        http.newCall(request).enqueue(object : Callback {
            override fun onFailure(call: Call, e: IOException) {
                report("No connection to $host.", false)
                scheduleReconnect()
            }

            override fun onResponse(call: Call, response: Response) {
                response.use {
                    val text = it.body?.string().orEmpty()
                    if (!it.isSuccessful) {
                        report(
                            when (it.code) {
                                401 -> "Code needed or expired. Ask for a code on the PC."
                                429 -> "Too many attempts. Ask for a new code."
                                else -> "Server answered HTTP ${it.code}."
                            },
                            false,
                        )
                        return
                    }
                    val supplied = runCatching { JSONObject(text).optString("token") }
                        .getOrDefault("")
                    if (supplied.isEmpty()) {
                        report("The server sent no token.", false)
                        return
                    }
                    token = supplied
                    main.post { listener.onPaired(supplied) }
                    connect()
                }
            }
        })
    }

    private fun connect() {
        closeSocket()
        val base = baseUrl(host).replaceFirst("http", "ws")
        val query = if (token.isEmpty()) "" else "?token=" + URLEncoder.encode(token, "UTF-8")
        val request = Request.Builder().url("$base/api/v1/ws$query").build()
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
                val refused = response?.code == 401
                report("Connection lost.", false)
                if (refused && token.isNotEmpty()) {
                    // The PC made a new token; ask for a fresh one.
                    token = ""
                    pair()
                } else {
                    scheduleReconnect()
                }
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
                if (token.isEmpty()) pair() else connect()
            }
        }, delay)
    }

    /** Sends one write or read op; the reply arrives as an ack. */
    fun command(op: String, arguments: JSONObject = JSONObject()) {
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
                main.post { listener.onWelcome(settings) }
                report("connected", true)
                val streams = JSONArray().put("frame").put("state").put("meas")
                val sub = JSONObject()
                    .put("type", "sub")
                    .put("streams", streams)
                    .put("fps", 10)
                    .put("columns", 500)
                socket?.send(sub.toString())
            }

            "frame" -> {
                val frame = parseFrame(message)
                main.post { listener.onFrame(frame) }
            }

            "state" -> {
                val settings = parseSettings(message.optJSONObject("settings"))
                main.post { listener.onSettings(settings) }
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
