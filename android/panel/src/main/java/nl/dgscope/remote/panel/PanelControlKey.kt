package nl.dgscope.remote.panel

import nl.dgscope.remote.panelText
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.interaction.collectIsPressedAsState
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.alpha
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.drawBehind
import androidx.compose.ui.draw.shadow
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.graphics.lerp
import androidx.compose.ui.hapticfeedback.HapticFeedbackType
import androidx.compose.ui.platform.LocalHapticFeedback
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.clearAndSetSemantics
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.selected
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import nl.dgscope.remote.ScopeColors

/** The key face may be inset in the header without reducing its touch target. */
@Composable
internal fun PanelControlKey(
    description: String,
    onClick: () -> Unit,
    modifier: Modifier,
    icon: Glyph? = null,
    label: String? = description,
    active: Boolean = false,
    accent: Color = ScopeColors.Accent,
    channel: Boolean = false,
    symbol: String? = null,
    badge: String? = null,
    autoscale: Boolean = false,
    inset: Dp = 0.dp,
    enabled: Boolean = true,
) {
    val haptic = LocalHapticFeedback.current
    val interactions = remember { MutableInteractionSource() }
    val pressed by interactions.collectIsPressedAsState()
    val shape = RoundedCornerShape(6.dp)
    val face = ScopeColors.Key
    val upper = when {
        autoscale -> Color(0xFF89454F)
        active -> lerp(face, accent, 0.26f)
        else -> lerp(face, ScopeColors.Text, 0.12f)
    }
    val lower = if (autoscale) Color(0xFF50272D) else lerp(face, ScopeColors.Background, 0.31f)
    val edge = when {
        autoscale -> Color(0xFFB36A71)
        active -> lerp(accent, ScopeColors.KeyEdge, 0.15f)
        else -> ScopeColors.KeyEdge
    }
    val gradient = if (pressed) listOf(lower, upper) else listOf(upper, lerp(upper, lower, 0.73f), lower)
    val labelInk = if (autoscale) Color.White else if (active) accent else ScopeColors.Text

    val spokenLabel = panelText(description)
    Box(
        modifier
            .then(if (enabled) Modifier else Modifier.alpha(0.44f))
            .semantics {
                contentDescription = spokenLabel
                if (active) selected = true
            }
            .clickable(
                enabled = enabled,
                interactionSource = interactions,
                indication = null,
                role = Role.Button,
                onClick = {
                    haptic.performHapticFeedback(HapticFeedbackType.TextHandleMove)
                    onClick()
                },
            )
            .padding(inset),
    ) {
        Box(
            Modifier.fillMaxSize()
                .drawBehind {
                    if (active) {
                        // A single outline stays luminous across all four edges.
                        val radius = CornerRadius(6.dp.toPx())
                        drawRoundRect(accent.copy(alpha = 0.18f), cornerRadius = radius, style = Stroke(5.dp.toPx()))
                        drawRoundRect(accent.copy(alpha = 0.32f), cornerRadius = radius, style = Stroke(3.dp.toPx()))
                    }
                }
                .shadow(if (pressed) 1.dp else 2.dp, shape, clip = false)
                .clip(shape)
                .background(Brush.verticalGradient(gradient))
                .border(if (active) 1.25.dp else 1.dp, edge, shape)
                .border(2.dp, Brush.verticalGradient(listOf(
                    Color.White.copy(alpha = 0.12f), Color.Transparent, Color.Black.copy(alpha = 0.20f),
                )), shape),
            contentAlignment = Alignment.Center,
        ) {
            Column(
                Modifier.clearAndSetSemantics {},
                horizontalAlignment = Alignment.CenterHorizontally,
                verticalArrangement = Arrangement.spacedBy(3.dp),
            ) {
                if (icon != null) {
                    PanelGlyph(icon, if (autoscale) Color.White else ScopeColors.Text, Modifier.size(21.dp), strokeWidth = 1.45.dp)
                } else if (channel) {
                    Box(Modifier.padding(vertical = 3.dp).size(20.dp, 2.dp).clip(CircleShape).background(accent))
                } else if (symbol != null) {
                    Text(
                        symbol, Modifier.height(21.dp), color = labelInk,
                        fontFamily = PanelMono, fontWeight = FontWeight.Bold,
                        fontSize = 14.sp, lineHeight = 19.sp, maxLines = 1,
                    )
                }
                if (label != null) {
                    Text(
                        panelText(label), color = labelInk, fontWeight = FontWeight.Bold,
                        fontSize = if (channel) 12.sp else 8.5.sp,
                        lineHeight = if (channel) 15.sp else 10.sp, letterSpacing = 0.25.sp,
                        maxLines = 1, softWrap = false,
                    )
                }
            }
            if (active) {
                Box(
                    Modifier.align(Alignment.TopEnd).padding(5.dp).size(4.dp)
                        .clip(CircleShape).background(accent),
                )
            }
            if (badge != null) {
                Text(
                    badge, Modifier.align(Alignment.TopStart).padding(start = 4.dp, top = 2.dp),
                    color = labelInk, fontSize = 7.sp, lineHeight = 8.sp, fontWeight = FontWeight.Bold,
                    maxLines = 1,
                )
            }
        }
    }
}
