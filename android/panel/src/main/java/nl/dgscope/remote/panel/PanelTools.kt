package nl.dgscope.remote.panel

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import nl.dgscope.remote.ScopeColors

/**
 * The last key row: the fading picture of the last sweeps, the average over a
 * number of sweeps, and the roll-back of the last seconds. Three keys fill the
 * first three slots of a six-key row; the rest stays open, so the row keeps the
 * same key size as the rows above.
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
            .padding(top = 4.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(6.dp),
    ) {
        PanelIconKey(
            PanelIcons.Persist,
            "PERSIST",
            onPersist,
            Modifier.weight(1f),
            active = persist,
            activeColor = ScopeColors.Channel1,
            activeText = ScopeColors.ActiveText,
            activeEdge = ScopeColors.Channel1,
        )
        PanelIconKey(
            PanelIcons.Average,
            "AVERAGE",
            onAverage,
            Modifier.weight(1f),
            active = average > 1,
            activeColor = ScopeColors.Accent,
            activeText = ScopeColors.ActiveText,
            activeEdge = ScopeColors.Accent,
            badge = if (average > 1) average.toString() else null,
        )
        PanelIconKey(
            PanelIcons.History,
            "HISTORY",
            onBack,
            Modifier.weight(1f),
            active = back,
            activeColor = ScopeColors.Run,
            activeText = ScopeColors.ActiveText,
            activeEdge = ScopeColors.Run,
        )
        repeat(3) { Spacer(Modifier.weight(1f)) }
    }
}
