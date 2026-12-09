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

/**
 * The phone side of DGscope's remote API. Pairing gives a token, the socket
 * carries hello/sub/cmd out and welcome/state/frame/meas in. Every callback
 * runs on the main thread, so the screens can write their state directly.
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

    /** Posts the pairing code and connects as soon as the token arrives. */
    fun pair(host: String, code: String) {
        val request = Request.Builder()
            .url(baseUrl(host) + "/api/v1/pair")
            .post(JSONObject().put("code", code).toString().toRequestBody(json))
            .build()
        http.newCall(request).enqueue(object : Callback {
            override fun onFailure(call: Call, e: IOException) {
                report("Geen verbinding met $host.", false)
            }

            override fun onResponse(call: Call, response: Response) {
                response.use {
                    val text = it.body?.string().orEmpty()
                    if (!it.isSuccessful) {
                        report(
                            when (it.code) {
                                401 -> "Code ongeldig of verlopen."
                                429 -> "Te veel pogingen. Vraag een nieuwe code aan."
                                else -> "Server gaf HTTP ${it.code}."
                            },
                            false,
                        )
                        return
                    }
                    val token = runCatching { JSONObject(text).optString("token") }.getOrDefault("")
                    if (token.isEmpty()) {
                        report("De server gaf geen token.", false)
                        return
                    }
                    main.post { listener.onPaired(token) }
                    connect(host, token)
                }
            }
        })
    }

    fun connect(host: String, token: String) {
        close()
        val base = baseUrl(host).replaceFirst("http", "ws")
        val query = if (token.isEmpty()) "" else "?token=" + URLEncoder.encode(token, "UTF-8")
        val request = Request.Builder().url("$base/api/v1/ws$query").build()
        report("verbinden…", false)
        socket = streaming.newWebSocket(request, object : WebSocketListener() {
            override fun onOpen(webSocket: WebSocket, response: Response) {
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
                report("Verbinding weg.", false)
            }

            override fun onClosed(webSocket: WebSocket, code: Int, reason: String) {
                report("los", false)
            }
        })
    }

    /** Sends one write or read op; the reply arrives as an ack. */
    fun command(op: String, arguments: JSONObject = JSONObject()) {
        val body = JSONObject()
            .put("type", "cmd")
            .put("id", nextId++)
            .put("op", op)
            .put("arguments", arguments)
        socket?.send(body.toString())
    }

    fun close() {
        socket?.close(1000, "bye")
        socket = null
    }

    private fun handle(text: String) {
        val message = runCatching { JSONObject(text) }.getOrNull() ?: return
        when (message.optString("type")) {
            "welcome" -> {
                val settings = parseSettings(message.optJSONObject("settings"))
                main.post { listener.onWelcome(settings) }
                report("verbonden", true)
                val streams = JSONArray().put("frame").put("state").put("meas")
                val sub = JSONObject()
                    .put("type", "sub")
                    .put("streams", streams)
                    .put("fps", 10)
                    .put("columns", 400)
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

            "error" -> report("Server: " + message.optString("code", "fout"), false)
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
