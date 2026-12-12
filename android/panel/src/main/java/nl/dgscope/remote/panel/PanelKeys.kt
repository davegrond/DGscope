package nl.dgscope.remote.panel

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import nl.dgscope.remote.ScopeCommands
import nl.dgscope.remote.RemoteState
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.ScopeKey
import org.json.JSONObject

/** The twelve keys under the knobs, in three rows of four. */
@Composable
fun PanelKeys(
    state: RemoteState,
    commands: ScopeCommands,
    selected: Int,
    notesOn: Boolean,
    onSelect: (Int) -> Unit,
    onMenu: () -> Unit,
    onNotes: () -> Unit,
    modifier: Modifier = Modifier,
) {
    val settings = state.settings
    val running = settings?.running == true
    val trigger = settings?.trigger

    Column(
        modifier.fillMaxWidth().padding(horizontal = 12.dp),
        verticalArrangement = Arrangement.spacedBy(4.dp),
    ) {
        KeyRow {
            Key("SETTINGS", Modifier.weight(1f), fontSize = 10.sp, onClick = onMenu)
            Key(
                "CH1",
                Modifier.weight(1f),
                active = selected == 1,
                activeColor = ScopeColors.Channel1,
                activeText = ScopeColors.ActiveText,
                onClick = { onSelect(1) },
            )
            Key(
                "CH2",
                Modifier.weight(1f),
                active = selected == 2,
                activeColor = ScopeColors.Channel2,
                activeText = ScopeColors.ActiveText,
                onClick = { onSelect(2) },
            )
            Key("AUTO", Modifier.weight(1f)) { commands.command("autoscale") }
        }
        KeyRow {
            Key("SINGLE", Modifier.weight(1f)) { commands.command("single") }
            Key("NORM", Modifier.weight(1f), active = trigger?.sweep == "normal") {
                commands.command("trigger.set", JSONObject().put("sweep", "normal"))
            }
            Key("TRIG CH1", Modifier.weight(1f), active = trigger?.source == 1) {
                commands.command("trigger.set", JSONObject().put("source", 1))
            }
            Key("TRIG CH2", Modifier.weight(1f), active = trigger?.source == 2) {
                commands.command("trigger.set", JSONObject().put("source", 2))
            }
        }
        KeyRow {
            Key(
                if (running) "STOP" else "START",
                Modifier.weight(1f),
                active = running,
                activeColor = ScopeColors.Warning,
                textColor = if (running) ScopeColors.Warning else null,
            ) { commands.command(if (running) "stop" else "run") }
            Key("CENTER", Modifier.weight(1f)) { commands.command("center") }
            Key("SLOPE", Modifier.weight(1f)) {
                commands.command(
                    "trigger.set",
                    JSONObject().put("slope", if (trigger?.slope == "falling") "rising" else "falling"),
                )
            }
            Key(
                "✎",
                Modifier.weight(1f),
                active = notesOn,
                activeColor = ScopeColors.Accent,
                fontSize = 15.sp,
            ) { onNotes() }
        }
    }
}

@Composable
private fun KeyRow(content: @Composable () -> Unit) {
    Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp)) { content() }
}

@Composable
private fun Key(
    text: String,
    modifier: Modifier = Modifier,
    active: Boolean = false,
    activeColor: androidx.compose.ui.graphics.Color = ScopeColors.KeyOn,
    activeText: androidx.compose.ui.graphics.Color = ScopeColors.KeyOnText,
    textColor: androidx.compose.ui.graphics.Color? = null,
    fontSize: androidx.compose.ui.unit.TextUnit = 12.sp,
    onClick: () -> Unit,
) {
    ScopeKey(
        text,
        onClick = onClick,
        modifier = modifier,
        active = active,
        activeColor = activeColor,
        activeText = activeText,
        height = 40.dp,
        fontSize = fontSize,
        textColor = textColor,
    )
}
