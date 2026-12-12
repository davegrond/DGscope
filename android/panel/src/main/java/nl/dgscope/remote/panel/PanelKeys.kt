package nl.dgscope.remote.panel

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import nl.dgscope.remote.RemoteState
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.ScopeCommands
import nl.dgscope.remote.ScopeKey
import org.json.JSONObject

/**
 * The twelve keys under the knobs, in two rows of six. CH1 and CH2 keep their
 * text, because the colour and the number are the clearest reading of a
 * channel; the other keys carry a line icon of their function.
 */
@Composable
fun PanelKeys(
    state: RemoteState,
    commands: ScopeCommands,
    selected: Int,
    onSelect: (Int) -> Unit,
    onMenu: () -> Unit,
    onGenerator: () -> Unit,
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
            PanelIconKey(
                PanelIcons.Settings,
                "SETTINGS",
                onMenu,
                Modifier.weight(1f),
            )
            Key(
                "CH1",
                Modifier.weight(1f),
                active = selected == 1,
                activeColor = ScopeColors.Channel1,
                activeText = ScopeColors.ActiveText,
            ) { onSelect(1) }
            Key(
                "CH2",
                Modifier.weight(1f),
                active = selected == 2,
                activeColor = ScopeColors.Channel2,
                activeText = ScopeColors.ActiveText,
            ) { onSelect(2) }
            PanelIconKey(
                PanelIcons.Auto,
                "AUTO",
                { commands.command("autoscale") },
                Modifier.weight(1f),
            )
            PanelIconKey(
                if (running) PanelIcons.Stop else PanelIcons.Start,
                if (running) "STOP" else "START",
                { commands.command(if (running) "stop" else "run") },
                Modifier.weight(1f),
                active = running,
                activeColor = ScopeColors.Warning,
                activeText = ScopeColors.ActiveText,
                activeEdge = ScopeColors.Warning,
                textColor = if (running) ScopeColors.Warning else null,
            )
            PanelIconKey(
                PanelIcons.Single,
                "SINGLE",
                { commands.command("single") },
                Modifier.weight(1f),
            )
        }
        KeyRow {
            PanelIconKey(
                PanelIcons.Norm,
                "NORM",
                { commands.command("trigger.set", JSONObject().put("sweep", "normal")) },
                Modifier.weight(1f),
                active = trigger?.sweep == "normal",
            )
            PanelIconKey(
                PanelIcons.Trigger1,
                "TRIG CH1",
                { commands.command("trigger.set", JSONObject().put("source", 1)) },
                Modifier.weight(1f),
                active = trigger?.source == 1,
                activeColor = ScopeColors.Channel1,
                activeText = ScopeColors.ActiveText,
                activeEdge = ScopeColors.Channel1,
            )
            PanelIconKey(
                PanelIcons.Trigger2,
                "TRIG CH2",
                { commands.command("trigger.set", JSONObject().put("source", 2)) },
                Modifier.weight(1f),
                active = trigger?.source == 2,
                activeColor = ScopeColors.Channel2,
                activeText = ScopeColors.ActiveText,
                activeEdge = ScopeColors.Channel2,
            )
            PanelIconKey(
                PanelIcons.Center,
                "CENTER",
                { commands.command("center") },
                Modifier.weight(1f),
            )
            PanelIconKey(
                if (trigger?.slope == "falling") PanelIcons.SlopeDown else PanelIcons.SlopeUp,
                "SLOPE",
                {
                    commands.command(
                        "trigger.set",
                        JSONObject().put("slope", if (trigger?.slope == "falling") "rising" else "falling"),
                    )
                },
                Modifier.weight(1f),
            )
            PanelIconKey(
                PanelIcons.Generator,
                "GEN",
                onGenerator,
                Modifier.weight(1f),
            )
        }
    }
}

@Composable
private fun KeyRow(content: @Composable () -> Unit) {
    Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(6.dp)) { content() }
}

@Composable
private fun Key(
    text: String,
    modifier: Modifier = Modifier,
    active: Boolean = false,
    activeColor: androidx.compose.ui.graphics.Color = ScopeColors.KeyOn,
    activeText: androidx.compose.ui.graphics.Color = ScopeColors.KeyOnText,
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
        fontSize = 12.sp,
    )
}
