package nl.dgscope.remote

import org.json.JSONObject

/**
 * Something that takes one scope command. The real client sends it over the
 * socket; the panel sends it to the virtual meter when the app runs alone.
 */
interface ScopeCommands {
    fun command(op: String, arguments: JSONObject = JSONObject())
}
