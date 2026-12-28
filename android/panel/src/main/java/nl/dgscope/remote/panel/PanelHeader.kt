package nl.dgscope.remote.panel

import nl.dgscope.remote.panelText
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.lerp
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import nl.dgscope.remote.MeterMode
import nl.dgscope.remote.RemoteState
import nl.dgscope.remote.ScopeColors

/** The connection lamp and the three keys share a single, fixed-height header. */
@Composable
fun PanelHeader(
    state: RemoteState,
    virtual: Boolean,
    mode: MeterMode,
    notesOn: Boolean,
    notesEnabled: Boolean,
    onNotes: () -> Unit,
    onSettings: () -> Unit,
    onHelp: () -> Unit,
    onPower: () -> Unit,
    fallback: Boolean = false,
) {
    val ink = when {
        virtual -> ScopeColors.Accent
        state.connected -> ScopeColors.Run
        else -> ScopeColors.TextDim
    }
    val shape = RoundedCornerShape(5.dp)
    Row(
        Modifier.fillMaxWidth().height(PanelHeaderHeight).padding(start = 5.dp, end = 2.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(8.dp),
    ) {
        Text(
            panelText(if (virtual && fallback) "OFFLINE" else "DGscope"), color = ScopeColors.Text, fontSize = 19.sp, lineHeight = 23.sp,
            fontWeight = FontWeight.Bold, maxLines = 1, softWrap = false,
        )
        Row(
            Modifier
                .clip(shape)
                .background(lerp(ScopeColors.Background, ink, 0.13f))
                .border(1.dp, lerp(ScopeColors.PanelEdge, ink, 0.34f), shape)
                .padding(horizontal = 7.dp, vertical = 4.dp),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(5.dp),
        ) {
            Box(Modifier.size(5.dp).clip(CircleShape).background(ink))
            Text(
                panelText(when {
                    virtual -> "VIRTUAL"
                    !state.connected -> "NO LINK"
                    mode == MeterMode.Dmm -> "DMM"
                    mode == MeterMode.Gen -> "GEN"
                    else -> "LIVE"
                }),
                color = ink, fontSize = 9.sp, lineHeight = 12.sp,
                fontFamily = PanelMono, fontWeight = FontWeight.Bold, letterSpacing = 0.5.sp,
                maxLines = 1, softWrap = false,
            )
        }
        Spacer(Modifier.weight(1f))
        Row(horizontalArrangement = Arrangement.spacedBy(4.dp)) {
            val target = Modifier.size(48.dp)
            if (notesEnabled) {
                PanelControlKey("NOTES", onNotes, target, icon = PanelIcons.Notes, label = null, active = notesOn, inset = 4.dp)
            } else {
                PanelControlKey("SETTINGS", onSettings, target, icon = PanelIcons.Settings, label = null, inset = 4.dp)
            }
            PanelControlKey("HELP", onHelp, target, icon = PanelIcons.Help, label = null, inset = 4.dp)
            PanelControlKey("POWER", onPower, target, icon = PanelIcons.Power, label = null, inset = 4.dp)
        }
    }
}
