package nl.dgscope.remote

import java.net.URLDecoder

/**
 * Reads the connect code from the server page of the PC.
 *
 * The PC shows a QR with dgscope://connect?host=192.168.1.142&port=8731. A
 * plain http address and a bare ip:port also work, so a typed note can be
 * scanned too. Any other QR content returns null and is ignored.
 */
object QrPayload {
    private const val DefaultPort = 8731

    /** Returns "host:port" for a DGscope code, or null for anything else. */
    fun host(text: String): String? {
        val raw = text.trim()
        if (raw.isEmpty())
            return null

        if (raw.startsWith("dgscope://", ignoreCase = true)) {
            val params = parse(raw.substringAfter('?', ""))
            val name = params["host"]?.trim().orEmpty()
            val port = params["port"]?.trim()?.toIntOrNull() ?: DefaultPort
            return join(name, port)
        }

        for (prefix in listOf("http://", "https://")) {
            if (!raw.startsWith(prefix, ignoreCase = true))
                continue
            val rest = raw.substring(prefix.length).substringBefore('/')
            val name = rest.substringBeforeLast(':', rest)
            val port = rest.substringAfterLast(':', "").toIntOrNull() ?: DefaultPort
            return join(name, port)
        }

        // A bare address, but only one that looks like a host: a word alone is
        // some other QR code, not a scope.
        val match = Regex("^([A-Za-z0-9][A-Za-z0-9._-]*)(?::(\\d{1,5}))?$").find(raw)
            ?: return null
        val name = match.groupValues[1]
        if (!name.contains('.') && name.lowercase() != "localhost")
            return null
        val port = match.groupValues[2].toIntOrNull() ?: DefaultPort
        return join(name, port)
    }

    private fun join(name: String, port: Int): String? {
        if (name.isEmpty() || port !in 1..65535)
            return null
        return "$name:$port"
    }

    private fun parse(query: String): Map<String, String> {
        val params = HashMap<String, String>()
        for (part in query.split('&')) {
            if (part.isEmpty())
                continue
            val key = part.substringBefore('=').lowercase()
            val value = runCatching {
                URLDecoder.decode(part.substringAfter('=', ""), "UTF-8")
            }.getOrDefault(part.substringAfter('=', ""))
            params[key] = value
        }
        return params
    }
}
