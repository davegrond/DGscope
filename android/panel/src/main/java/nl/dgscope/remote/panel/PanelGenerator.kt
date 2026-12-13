package nl.dgscope.remote.panel

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.hapticfeedback.HapticFeedbackType
import androidx.compose.ui.platform.LocalHapticFeedback
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.TextUnit
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import nl.dgscope.remote.GenLadder
import nl.dgscope.remote.GeneratorState
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.ScopeCommands
import nl.dgscope.remote.ScopeKey
import nl.dgscope.remote.formatPercent
import nl.dgscope.remote.formatValue
import nl.dgscope.remote.ladderStep
import org.json.JSONObject

private data class GenShape(val command: String, val label: String)

private val GenShapeList = listOf(
    GenShape("SIN", "SINE"),
    GenShape("SQU", "SQUARE"),
    GenShape("TRI", "TRIANGLE"),
    GenShape("HALF", "HALF SINE"),
    GenShape("POS", "POSITIVE"),
    GenShape("RAMP", "SAWTOOTH"),
)

/**
 * The generator as its own screen. It sets the meter in GEN mode or the
 * virtual generator in Virtual mode, and in Virtual it can hang a probe on the
 * output. Every key sends at once; the screen shows what the meter confirms.
 *
 * The preview sits at the top and keeps one size. Under it the controls always
 * keep the same order and the same height: waveform, frequency, duty, output
 * and probe. Nothing appears or moves when a setting changes, so a finger
 * finds the same key at the same place every time.
 */
@Composable
fun PanelGenerator(
    gen: GeneratorState?,
    virtual: Boolean,
    coupled: Set<Int>,
    message: String?,
    commands: ScopeCommands,
    onCouple: (Int, Boolean) -> Unit,
    onScope: () -> Unit,
    modifier: Modifier = Modifier,
) {
    val shape = gen?.shape?.uppercase()?.let { if (it == "SQUARE") "SQU" else it }
    val square = shape == "SQU"
    val spec = GenShapeList.firstOrNull { it.command == shape }
    val frequency = gen?.frequency
    val duty = gen?.duty ?: 50.0
    val output = gen?.output == true

    val setShape: (String) -> Unit = { next ->
        commands.command("generator.set", JSONObject().put("shape", next))
        // A shape is a range change for the meter. Send the wanted frequency
        // again, as the desktop does, so the meter keeps it.
        val hz = frequency
        if (hz != null && hz > 0.0)
            commands.command("generator.set", JSONObject().put("frequency", hz))
    }
    val stepFrequency: (Int) -> Unit = { step ->
        commands.command(
            "generator.set",
            JSONObject().put("frequency", ladderStep(frequency ?: 1000.0, step, GenLadder)),
        )
    }
    val stepDuty: (Int) -> Unit = { step ->
        commands.command(
            "generator.set",
            JSONObject().put("duty", (duty + step).coerceIn(1.0, 99.0)),
        )
    }

    Column(
        modifier.fillMaxSize().padding(horizontal = 12.dp, vertical = 6.dp),
        verticalArrangement = Arrangement.spacedBy(8.dp),
    ) {
        Row(
            Modifier.fillMaxWidth().height(28.dp),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(8.dp),
        ) {
            Text(
                "GENERATOR",
                color = ScopeColors.Run,
                fontSize = 12.sp,
                fontWeight = FontWeight.Bold,
                letterSpacing = 1.sp,
            )
            Text(
                if (virtual) "VIRTUAL METER" else "METER",
                color = ScopeColors.TextDim,
                fontSize = 8.sp,
                fontWeight = FontWeight.Bold,
                letterSpacing = 1.sp,
            )
            Spacer(Modifier.weight(1f))
            ScopeKey(
                "SCOPE",
                onClick = onScope,
                height = 28.dp,
                fontSize = 9.sp,
                textColor = ScopeColors.Run,
                modifier = Modifier.width(76.dp),
            )
        }

        // One small picture at the top. Its labels are part of the frame, so
        // the waveform itself never has to make room for text.
        Box(
            Modifier
                .fillMaxWidth()
                .height(124.dp)
                .clip(RoundedCornerShape(10.dp))
                .background(ScopeColors.Background)
                .border(1.dp, if (output) ScopeColors.Run else ScopeColors.PanelEdge, RoundedCornerShape(10.dp)),
        ) {
            WavePreview(shape, duty)
            Row(
                Modifier.fillMaxWidth().padding(horizontal = 10.dp, vertical = 8.dp),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                Text(
                    "PREVIEW",
                    color = ScopeColors.TextDim,
                    fontSize = 8.sp,
                    fontWeight = FontWeight.Bold,
                    letterSpacing = 1.sp,
                )
                Spacer(Modifier.weight(1f))
                Text(
                    spec?.label ?: "WAITING",
                    color = if (shape == null) ScopeColors.TextDim else ScopeColors.Run,
                    fontSize = 9.sp,
                    fontWeight = FontWeight.Bold,
                    letterSpacing = 1.sp,
                )
            }
            Row(
                Modifier.align(Alignment.BottomCenter).fillMaxWidth().padding(horizontal = 10.dp, vertical = 8.dp),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                Text(
                    if (output) "OUTPUT ON" else "OUTPUT OFF",
                    color = if (output) ScopeColors.Run else ScopeColors.TextDim,
                    fontSize = 8.sp,
                    fontWeight = FontWeight.Bold,
                    letterSpacing = 1.sp,
                )
                Spacer(Modifier.weight(1f))
                Text(
                    formatValue(frequency, "Hz"),
                    color = ScopeColors.Text,
                    fontSize = 11.sp,
                    fontFamily = FontFamily.Monospace,
                    maxLines = 1,
                )
            }
        }

        // The controls keep one order and one size. The column scrolls only
        // when the screen is too short; no setting changes the layout.
        Column(
            Modifier.fillMaxWidth().weight(1f).verticalScroll(rememberScrollState()),
            verticalArrangement = Arrangement.spacedBy(9.dp),
        ) {
            GenCard("WAVEFORM") {
                for (row in GenShapeList.chunked(3)) {
                    Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                        for (entry in row) {
                            ShapeKey(
                                entry = entry,
                                active = entry.command == shape,
                                onClick = { setShape(entry.command) },
                                modifier = Modifier.weight(1f),
                            )
                        }
                    }
                }
            }

            GenCard("FREQUENCY · 1-2-5 STEPS") {
                Row(
                    Modifier.fillMaxWidth(),
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.spacedBy(8.dp),
                ) {
                    ScopeKey(
                        "−",
                        onClick = { stepFrequency(-1) },
                        height = 64.dp,
                        fontSize = 26.sp,
                        modifier = Modifier.weight(1f),
                    )
                    GenValue(
                        formatValue(frequency, "Hz"),
                        modifier = Modifier.weight(2.4f),
                        height = 64.dp,
                        fontSize = 30.sp,
                    )
                    ScopeKey(
                        "+",
                        onClick = { stepFrequency(1) },
                        height = 64.dp,
                        fontSize = 26.sp,
                        modifier = Modifier.weight(1f),
                    )
                }
            }

            // Duty belongs to the square wave. The keys stay in place but go
            // quiet for the other shapes, so the screen never shifts.
            GenCard("DUTY · SQUARE WAVE") {
                Row(
                    Modifier.fillMaxWidth(),
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.spacedBy(8.dp),
                ) {
                    ScopeKey(
                        "−",
                        onClick = { stepDuty(-1) },
                        enabled = square,
                        height = 50.dp,
                        fontSize = 22.sp,
                        modifier = Modifier.weight(1f),
                    )
                    GenValue(
                        formatPercent(duty),
                        modifier = Modifier.weight(1.6f),
                        height = 50.dp,
                        fontSize = 22.sp,
                        color = if (square) ScopeColors.Text else ScopeColors.TextDim,
                    )
                    ScopeKey(
                        "+",
                        onClick = { stepDuty(1) },
                        enabled = square,
                        height = 50.dp,
                        fontSize = 22.sp,
                        modifier = Modifier.weight(1f),
                    )
                }
            }

            GenCard("OUTPUT") {
                ScopeKey(
                    if (output) "ON" else "OFF",
                    onClick = { commands.command("generator.set", JSONObject().put("output", !output)) },
                    active = output,
                    activeColor = ScopeColors.Run,
                    activeText = ScopeColors.ActiveText,
                    activeEdge = ScopeColors.Run,
                    led = output,
                    height = 56.dp,
                    fontSize = 14.sp,
                    modifier = Modifier.fillMaxWidth(),
                )
            }

            // A probe only follows the generator in Virtual mode. The keys are
            // always here, so switching mode does not move the row above them.
            GenCard("PROBE · VIRTUAL MODE") {
                Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                    ScopeKey(
                        "CH1",
                        onClick = { onCouple(1, 1 !in coupled) },
                        active = 1 in coupled,
                        activeColor = ScopeColors.Channel1,
                        activeText = ScopeColors.ActiveText,
                        activeEdge = ScopeColors.Channel1,
                        enabled = virtual,
                        height = 50.dp,
                        fontSize = 12.sp,
                        modifier = Modifier.weight(1f),
                    )
                    ScopeKey(
                        "CH2",
                        onClick = { onCouple(2, 2 !in coupled) },
                        active = 2 in coupled,
                        activeColor = ScopeColors.Channel2,
                        activeText = ScopeColors.ActiveText,
                        activeEdge = ScopeColors.Channel2,
                        enabled = virtual,
                        height = 50.dp,
                        fontSize = 12.sp,
                        modifier = Modifier.weight(1f),
                    )
                }
            }
        }

        // One fixed line above the bottom of the screen. A note replaces the
        // hint for a moment, but the line keeps its height.
        Box(Modifier.fillMaxWidth().height(26.dp), contentAlignment = Alignment.CenterStart) {
            Text(
                message ?: if (virtual) {
                    "Tap CH1 or CH2 to let a channel follow the output."
                } else {
                    "The meter confirms every setting. SCOPE returns to the trace."
                },
                color = ScopeColors.TextDim,
                fontSize = 9.sp,
                lineHeight = 11.sp,
                maxLines = 2,
            )
        }
    }
}

/** A card with a small name above its keys, like the cards on the scope keys. */
@Composable
private fun GenCard(title: String, content: @Composable () -> Unit) {
    val shape = RoundedCornerShape(10.dp)
    Column(
        Modifier
            .fillMaxWidth()
            .clip(shape)
            .background(ScopeColors.Panel)
            .border(1.dp, ScopeColors.PanelEdge, shape)
            .padding(10.dp),
        verticalArrangement = Arrangement.spacedBy(7.dp),
    ) {
        Text(
            title,
            color = ScopeColors.TextDim,
            fontSize = 8.sp,
            lineHeight = 9.sp,
            fontWeight = FontWeight.Bold,
            letterSpacing = 1.sp,
            modifier = Modifier.padding(start = 2.dp),
        )
        content()
    }
}

/** A readout in the same key shape as the step keys. */
@Composable
private fun GenValue(
    text: String,
    modifier: Modifier = Modifier,
    height: Dp,
    fontSize: TextUnit,
    color: Color = ScopeColors.Text,
) {
    Box(
        modifier
            .height(height)
            .clip(RoundedCornerShape(6.dp))
            .background(ScopeColors.Background)
            .border(1.dp, ScopeColors.Frame, RoundedCornerShape(6.dp)),
        contentAlignment = Alignment.Center,
    ) {
        Text(
            text,
            color = color,
            fontSize = fontSize,
            lineHeight = fontSize * 1.1f,
            fontFamily = FontFamily.Monospace,
            fontWeight = FontWeight.Medium,
            maxLines = 1,
        )
    }
}

/** A waveform key: the shape in miniature beside its name. */
@Composable
private fun ShapeKey(
    entry: GenShape,
    active: Boolean,
    onClick: () -> Unit,
    modifier: Modifier = Modifier,
) {
    val shape = RoundedCornerShape(6.dp)
    val fill = if (active) ScopeColors.Run else ScopeColors.Key
    val ink = if (active) ScopeColors.ActiveText else ScopeColors.Text
    val edge = if (active) ScopeColors.Run else ScopeColors.KeyEdge
    val haptic = LocalHapticFeedback.current
    val interactions = remember { MutableInteractionSource() }

    Row(
        modifier
            .height(50.dp)
            .clip(shape)
            .background(fill)
            .border(1.dp, edge, shape)
            .clickable(interactionSource = interactions, indication = null) {
                haptic.performHapticFeedback(HapticFeedbackType.TextHandleMove)
                onClick()
            }
            .padding(horizontal = 7.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(5.dp),
    ) {
        Canvas(Modifier.width(26.dp).height(20.dp)) {
            if (size.width <= 0f || size.height <= 0f) return@Canvas
            val path = Path()
            val count = 48
            for (i in 0 until count) {
                val level = generatorWave(entry.command, 50.0, i.toDouble() / (count - 1))
                val x = i * size.width / (count - 1)
                val y = size.height * (0.9 - level * 0.8)
                if (i == 0) path.moveTo(x, y.toFloat()) else path.lineTo(x, y.toFloat())
            }
            drawPath(path, ink, style = Stroke(width = 1.4.dp.toPx()))
        }
        Text(
            entry.label,
            color = ink,
            fontSize = 8.sp,
            lineHeight = 9.sp,
            fontWeight = FontWeight.Bold,
            maxLines = 2,
        )
    }
}

/** Two cycles of the current shape, with a light grid behind it. */
@Composable
private fun WavePreview(shape: String?, duty: Double) {
    Canvas(Modifier.fillMaxSize().padding(start = 10.dp, end = 10.dp, top = 30.dp, bottom = 26.dp)) {
        if (size.width <= 0f || size.height <= 0f) return@Canvas

        for (i in 1..3) {
            val x = size.width * i / 4f
            val y = size.height * i / 4f
            drawLine(ScopeColors.Frame.copy(alpha = 0.45f), Offset(x, 0f), Offset(x, size.height), strokeWidth = 1f)
            drawLine(ScopeColors.Frame.copy(alpha = 0.45f), Offset(0f, y), Offset(size.width, y), strokeWidth = 1f)
        }
        drawLine(
            ScopeColors.Frame,
            Offset(0f, size.height / 2f),
            Offset(size.width, size.height / 2f),
            strokeWidth = 1f,
        )

        val count = 320
        val path = Path()
        for (i in 0 until count) {
            // Stop just before the end of the second cycle: the wrap at 2.0
            // would draw a one-pixel edge at the right side of a square wave.
            val level = generatorWave(shape, duty, i.toDouble() / (count - 1) * 1.999)
            val x = i * size.width / (count - 1)
            val y = size.height * (0.9 - level * 0.8)
            if (i == 0) path.moveTo(x, y.toFloat()) else path.lineTo(x, y.toFloat())
        }
        drawPath(path, ScopeColors.Run.copy(alpha = 0.20f), style = Stroke(width = 7.dp.toPx()))
        drawPath(path, ScopeColors.Run, style = Stroke(width = 2.dp.toPx()))
    }
}
