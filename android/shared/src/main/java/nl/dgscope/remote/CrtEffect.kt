package nl.dgscope.remote

import androidx.compose.animation.core.Animatable
import androidx.compose.animation.core.LinearEasing
import androidx.compose.animation.core.tween
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.remember
import androidx.compose.runtime.withFrameNanos
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.graphicsLayer
import androidx.compose.ui.unit.dp
import androidx.compose.ui.util.lerp

/**
 * The power of the tube. A real screen lights a dot, opens it to a line and
 * then to a picture; when it goes, the picture falls back to a line and a dot.
 * The timings follow the CRT transitions of pixelfx and the classic CSS
 * turn-on: about 0.7 s on, about 0.55 s off.
 */
class CrtPower internal constructor() {
    internal val open = Animatable(0f)
    internal val off = Animatable(0f)

    /** Dot, line, raster: one short warm-up. */
    suspend fun powerOn() {
        open.snapTo(0f)
        open.animateTo(1f, tween(durationMillis = 720, easing = LinearEasing))
    }

    /** Collapse to a line, then a dot, then black. */
    suspend fun powerOff() {
        off.animateTo(1f, tween(durationMillis = 560, easing = LinearEasing))
    }
}

@Composable
fun rememberCrtPower(): CrtPower = remember { CrtPower() }

/**
 * Draws [content] as the picture of a tube. The content is squeezed with a
 * scale, so the line really is the picture and not a drawn bar. A glow, a
 * white flash and fine scanlines finish the look.
 */
@Composable
fun CrtScreen(
    power: CrtPower,
    modifier: Modifier = Modifier,
    content: @Composable () -> Unit,
) {
    LaunchedEffect(power) {
        // Wait for the first frames: the launcher splash hides the app until
        // then, and a tube that opens behind it is a tube nobody sees.
        withFrameNanos { }
        withFrameNanos { }
        power.powerOn()
    }

    val open = power.open.value
    val off = power.off.value

    // The dot widens to a full line in the first fifth, then the line opens
    // upward and downward into the picture.
    val openX = if (open < 0.18f) lerp(0.004f, 1f, smooth(open / 0.18f)) else 1f
    val openY = if (open < 0.42f) lerp(0.005f, 0.03f, open / 0.42f)
    else lerp(0.03f, 1f, smooth((open - 0.42f) / 0.58f))

    // Going down: picture to a line, line to a dot.
    val offY = if (off < 0.5f) lerp(1f, 0.006f, smooth(off / 0.5f)) else 0.006f
    val offX = if (off < 0.45f) 1f
    else lerp(1f, 0.003f, smooth(((off - 0.45f) / 0.3f).coerceIn(0f, 1f))).coerceAtLeast(0.003f)

    val bootGlow = 1f - smooth((open / 0.9f).coerceIn(0f, 1f))
    val offGlow = smooth((off / 0.3f).coerceIn(0f, 1f)) * (1f - smooth(((off - 0.7f) / 0.3f).coerceIn(0f, 1f)))
    val glow = if (off > 0f) offGlow * 0.95f else bootGlow * 0.8f
    val flash = if (off > 0f) offGlow * 0.4f else bootGlow * 0.22f
    val blackout = ((off - 0.88f) / 0.12f).coerceIn(0f, 1f)

    Box(modifier.fillMaxSize().background(Color.Black)) {
        Box(
            Modifier
                .fillMaxSize()
                .graphicsLayer {
                    scaleX = openX * offX
                    scaleY = openY * offY
                },
        ) {
            content()
        }

        Canvas(Modifier.fillMaxSize()) {
            val center = Offset(size.width / 2f, size.height / 2f)
            if (glow > 0.01f) {
                val radius = size.maxDimension * 0.6f
                drawCircle(
                    brush = Brush.radialGradient(
                        colors = listOf(Color(0x99BFF6FF), Color(0x33BFF6FF), Color.Transparent),
                        center = center,
                        radius = radius,
                    ),
                    radius = radius,
                    center = center,
                    alpha = glow,
                )
                // The line itself: white hot, with a pale fringe.
                val half = size.width * openX * offX / 2f
                drawLine(Color(0xFFDFF6FF), center.copy(x = center.x - half), center.copy(x = center.x + half), strokeWidth = 3.dp.toPx())
                drawLine(Color(0x66BFF6FF), center.copy(x = center.x - half), center.copy(x = center.x + half), strokeWidth = 9.dp.toPx())
            }

            if (flash > 0.01f)
                drawRect(Color.White.copy(alpha = flash))

            // Fine scanlines while the picture settles.
            if (off <= 0f && open < 1f) {
                val step = 3.dp.toPx()
                var y = 0f
                while (y < size.height) {
                    drawLine(
                        Color.Black.copy(alpha = 0.18f * (1f - open)),
                        Offset(0f, y),
                        Offset(size.width, y),
                        strokeWidth = 1.dp.toPx(),
                    )
                    y += step
                }
            }

            if (blackout > 0f)
                drawRect(Color.Black.copy(alpha = blackout))
        }
    }
}

private fun smooth(value: Float): Float {
    val x = value.coerceIn(0f, 1f)
    return x * x * (3f - 2f * x)
}
