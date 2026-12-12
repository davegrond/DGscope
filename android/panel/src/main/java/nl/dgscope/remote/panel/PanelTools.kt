package nl.dgscope.remote.panel

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.ScopeKey

/**
 * The second key row: the fading picture of the last sweeps, the average over a
 * number of sweeps, and the roll-back of the last seconds.
 */
@Composable
fun PanelTools(
    persist: Boolean,
    average: Int,
    back: Boolean,
    onPersist: () -> Unit,
    onAverage: () -> Unit,
    onBack: () -> Unit,
) {
    Row(
        Modifier
            .fillMaxWidth()
            .padding(horizontal = 12.dp)
            .padding(top = 6.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(6.dp),
    ) {
        ScopeKey(
            "PERSIST",
            onClick = onPersist,
            active = persist,
            activeColor = ScopeColors.Channel1,
            activeText = ScopeColors.ActiveText,
            activeEdge = ScopeColors.Channel1,
            height = 40.dp,
            fontSize = 9.sp,
            modifier = Modifier.weight(1f),
        )
        ScopeKey(
            if (average > 1) "AVERAGE $average" else "AVERAGE",
            onClick = onAverage,
            active = average > 1,
            activeColor = ScopeColors.Accent,
            activeText = ScopeColors.ActiveText,
            activeEdge = ScopeColors.Accent,
            height = 40.dp,
            fontSize = 9.sp,
            modifier = Modifier.weight(1f),
        )
        ScopeKey(
            if (back) "LIVE" else "HISTORY",
            onClick = onBack,
            active = back,
            activeColor = ScopeColors.Run,
            activeText = ScopeColors.ActiveText,
            activeEdge = ScopeColors.Run,
            height = 40.dp,
            fontSize = 9.sp,
            modifier = Modifier.weight(1f),
        )
    }
}
