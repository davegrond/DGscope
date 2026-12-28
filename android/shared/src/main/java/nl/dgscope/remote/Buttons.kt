package nl.dgscope.remote

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.gestures.detectTapGestures
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.interaction.collectIsPressedAsState
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.hapticfeedback.HapticFeedbackType
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.platform.LocalHapticFeedback
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.TextUnit
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.delay

/**
 * The one key of the app, in the look of the desktop toolbar: a flat key with
 * one edge, a light line on top when pressed, and a small LED in the corner
 * when the key is on. A tap gives a short tick of feedback, so a key answers
 * even when the plot does not change.
 */
@Composable
fun ScopeKey(
    text: String,
    onClick: () -> Unit,
    modifier: Modifier = Modifier,
    active: Boolean = false,
    activeColor: Color = ScopeColors.KeyOn,
    activeText: Color = ScopeColors.KeyOnText,
    activeEdge: Color? = null,
    height: Dp = 34.dp,
    fontSize: TextUnit = 11.sp,
    mono: Boolean = false,
    led: Boolean = false,
    textColor: Color? = null,
    enabled: Boolean = true,
    icon: (@Composable (Color) -> Unit)? = null,
    badge: String? = null,
) {
    val label = panelText(text)
    val badgeLabel = badge?.let { panelText(it) }
    val haptic = LocalHapticFeedback.current
    val interactions = remember { MutableInteractionSource() }
    val pressed by interactions.collectIsPressedAsState()
    val shape = RoundedCornerShape(6.dp)
    val fill = when {
        !enabled -> ScopeColors.Key.copy(alpha = 0.45f)
        pressed -> ScopeColors.KeyPressed
        active -> activeColor
        else -> ScopeColors.Key
    }
    val ink = when {
        !enabled -> ScopeColors.TextDim.copy(alpha = 0.6f)
        active -> activeText
        textColor != null -> textColor
        else -> ScopeColors.Text
    }
    val edge = when {
        !enabled -> ScopeColors.ButtonEdge.copy(alpha = 0.6f)
        active -> activeEdge ?: ScopeColors.KeyOnEdge
        else -> ScopeColors.KeyEdge
    }
    Box(
        modifier
            .height(height)
            .clip(shape)
            .background(fill)
            .border(1.dp, edge, shape)
            .semantics { if (icon != null) contentDescription = label }
            .clickable(
                interactionSource = interactions,
                indication = null,
                enabled = enabled,
                onClick = {
                    haptic.performHapticFeedback(HapticFeedbackType.TextHandleMove)
                    onClick()
                },
            ),
        contentAlignment = Alignment.Center,
    ) {
        if (icon != null) {
            // A drawn icon fills 80% of the key height, so it stays clear of
            // the 1 dp edge on every key size.
            Box(Modifier.size(height * 0.8f)) { icon(ink) }
        } else {
            Text(
                label,
                color = ink,
                fontSize = fontSize,
                fontWeight = FontWeight.Bold,
                fontFamily = if (mono) FontFamily.Monospace else FontFamily.Default,
                maxLines = 1,
                modifier = Modifier.padding(horizontal = 8.dp),
            )
        }
        if (badgeLabel != null) {
            Text(
                badgeLabel,
                color = ink,
                fontSize = 7.sp,
                lineHeight = 8.sp,
                fontWeight = FontWeight.Bold,
                maxLines = 1,
                modifier = Modifier.align(Alignment.BottomCenter).padding(bottom = 1.dp),
            )
        }
        if (led && active) {
            Box(
                Modifier
                    .align(Alignment.TopEnd)
                    .padding(4.dp)
                    .size(5.dp)
                    .clip(CircleShape)
                    .background(ScopeColors.Led),
            )
        }
    }
}

/** A key that repeats while it is held, for the − and + steps. */
@Composable
fun StepKey(
    text: String,
    onStep: () -> Unit,
    modifier: Modifier = Modifier,
    height: Dp = 28.dp,
) {
    val haptic = LocalHapticFeedback.current
    val current = rememberUpdatedState(onStep)
    var pressed by remember { mutableStateOf(false) }

    LaunchedEffect(pressed) {
        if (!pressed)
            return@LaunchedEffect
        delay(450)
        while (true) {
            current.value()
            delay(140)
        }
    }

    Box(
        modifier
            .height(height)
            .clip(RoundedCornerShape(6.dp))
            .background(if (pressed) ScopeColors.KeyPressed else ScopeColors.Key)
            .border(1.dp, ScopeColors.KeyEdge, RoundedCornerShape(6.dp))
            .pointerInput(Unit) {
                detectTapGestures(
                    onPress = {
                        pressed = true
                        current.value()
                        haptic.performHapticFeedback(HapticFeedbackType.TextHandleMove)
                        tryAwaitRelease()
                        pressed = false
                    },
                )
            },
        contentAlignment = Alignment.Center,
    ) {
        Text(text, color = ScopeColors.Text, fontSize = 16.sp, fontWeight = FontWeight.Bold)
    }
}

/** A key that stays on when its value is chosen: CH1, CH2, AUTO, NORM, ENKEL. */
@Composable
fun SelectKey(
    text: String,
    selected: Boolean,
    modifier: Modifier = Modifier,
    color: Color = ScopeColors.Active,
    height: Dp = 26.dp,
    onClick: () -> Unit,
) {
    ScopeKey(
        text = text,
        onClick = onClick,
        modifier = modifier,
        active = selected,
        activeColor = color,
        activeText = ScopeColors.ActiveText,
        activeEdge = color,
        height = height,
    )
}

/** A readout between two step keys: the same key shape, without a tap. */
@Composable
fun ValueField(text: String, modifier: Modifier = Modifier, height: Dp = 28.dp) {
    Box(
        modifier
            .height(height)
            .clip(RoundedCornerShape(6.dp))
            .background(ScopeColors.Key)
            .border(1.dp, ScopeColors.KeyEdge, RoundedCornerShape(6.dp)),
        contentAlignment = Alignment.Center,
    ) {
        Text(
            text,
            color = ScopeColors.Text,
            fontSize = 12.sp,
            fontFamily = FontFamily.Monospace,
            maxLines = 1,
        )
    }
}
