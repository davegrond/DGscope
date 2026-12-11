package nl.dgscope.remote

import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.darkColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color

/** The colours the scope uses: a black screen, like the meter itself. */
object ScopeColors {
    val Background = Color(0xFF000000)
    val Panel = Color(0xFF0E1216)
    val PanelEdge = Color(0xFF2A323D)
    // The line around the screen: close to the black screen, so it shows the
    // edge without drawing the eye away from the traces.
    val Frame = Color(0xFF26303B)
    val Grid = Color(0xFF1B2431)
    val GridAxis = Color(0xFF37475C)
    val Text = Color(0xFFE5E7EB)
    val TextDim = Color(0xFF9AA5B1)
    val Channel1 = Color(0xFFFACC15)
    val Channel2 = Color(0xFF2DD4BF)
    // Knob pointers: white for time, orange for the trigger and pink for
    // V/div, the same accents the desktop front panel uses.
    val Time = Color(0xFFEEF8FF)
    val Trigger = Color(0xFFFB923C)
    val Vdiv = Color(0xFFE879C9)
    val Run = Color(0xFF4ADE80)
    val Warning = Color(0xFFF87171)
    val Accent = Color(0xFFC4B5FD)
    val Button = Color(0xFF1B222B)
    val ButtonEdge = Color(0xFF2C3642)
    // Keys follow the desktop toolbar: a flat plate, one edge, a light
    // line on top, and a teal face with a cyan LED when the key is on.
    val Key = Color(0xFF22303C)
    val KeyEdge = Color(0xFF33475A)
    val KeyPressed = Color(0xFF1B2836)
    val KeyOn = Color(0xFF17566E)
    val KeyOnEdge = Color(0xFF4AA8C6)
    val KeyOnText = Color(0xFFEAFAFF)
    val Led = Color(0xFF5AD0EF)
    val Active = Color(0xFFC4B5FD)
    val ActiveText = Color(0xFF16121F)
}

@Composable
fun DgscopeTheme(content: @Composable () -> Unit) {
    MaterialTheme(
        colorScheme = darkColorScheme(
            primary = ScopeColors.Accent,
            onPrimary = ScopeColors.ActiveText,
            background = ScopeColors.Background,
            onBackground = ScopeColors.Text,
            surface = ScopeColors.Panel,
            onSurface = ScopeColors.Text,
            surfaceVariant = ScopeColors.Button,
            onSurfaceVariant = ScopeColors.TextDim,
            outline = ScopeColors.PanelEdge,
            error = ScopeColors.Warning,
        ),
        content = content,
    )
}
