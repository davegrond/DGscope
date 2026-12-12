package nl.dgscope.remote.panel

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import nl.dgscope.remote.MeterMode
import nl.dgscope.remote.RemoteState
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.ScopeKey

/** The name, the link lamp, the mode, and the notes, help and power keys. */
@Composable
fun PanelHeader(
    state: RemoteState,
    virtual: Boolean,
    mode: MeterMode,
    notesOn: Boolean,
    notesEnabled: Boolean,
    onNotes: () -> Unit,
    onHelp: () -> Unit,
    onPower: () -> Unit,
) {
    Row(
        Modifier
            .fillMaxWidth()
            .height(44.dp)
            .background(ScopeColors.Panel)
            .padding(horizontal = 8.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(8.dp),
    ) {
        Text("DGscope", color = ScopeColors.Text, fontSize = 16.sp, lineHeight = 19.sp, fontWeight = FontWeight.Bold)
        Row(
            Modifier
                .clip(RoundedCornerShape(4.dp))
                .background(ScopeColors.Background)
                .padding(horizontal = 6.dp, vertical = 3.dp),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(4.dp),
        ) {
            Box(
                Modifier
                    .size(6.dp)
                    .clip(CircleShape)
                    .background(if (virtual || state.connected) ScopeColors.Run else ScopeColors.TextDim),
            )
            Text(
                when {
                    virtual -> "VIRTUAL"
                    !state.connected -> "NO LINK"
                    mode == MeterMode.Dmm -> "DMM"
                    mode == MeterMode.Gen -> "GEN"
                    else -> "LIVE"
                },
                color = if (virtual || state.connected) ScopeColors.Run else ScopeColors.TextDim,
                fontSize = 9.sp,
                lineHeight = 11.sp,
                fontFamily = FontFamily.Monospace,
            )
        }
        // The status takes the room that is left, so three keys still fit on a
        // narrow screen.
        Text(
            if (virtual) "virtual" else state.status,
            color = ScopeColors.TextDim,
            fontSize = 8.sp,
            lineHeight = 10.sp,
            maxLines = 1,
            overflow = TextOverflow.Ellipsis,
            textAlign = TextAlign.End,
            modifier = Modifier.weight(1f),
        )
        if (notesEnabled) {
            ScopeKey(
                "✎",
                onClick = onNotes,
                active = notesOn,
                activeColor = ScopeColors.Accent,
                activeText = ScopeColors.ActiveText,
                activeEdge = ScopeColors.Accent,
                height = 32.dp,
                fontSize = 15.sp,
                modifier = Modifier.width(38.dp),
            )
        }
        ScopeKey(
            "?",
            onClick = onHelp,
            height = 32.dp,
            fontSize = 16.sp,
            modifier = Modifier.width(38.dp),
        )
        PanelIconKey(
            PanelIcons.Power,
            "POWER",
            onPower,
            Modifier.width(38.dp),
            height = 32.dp,
        )
    }
}
