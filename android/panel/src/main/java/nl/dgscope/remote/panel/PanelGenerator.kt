package nl.dgscope.remote.panel

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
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
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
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
        modifier.fillMaxSize().padding(horizontal = 14.dp, vertical = 6.dp),
        verticalArrangement = Arrangement.spacedBy(8.dp),
    ) {
        Row(
            Modifier.fillMaxWidth(),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(8.dp),
        ) {
            Text("GENERATOR", color = ScopeColors.Run, fontSize = 12.sp, fontWeight = FontWeight.Bold)
            Text(
                spec?.label ?: shape ?: "waiting for the meter",
                color = ScopeColors.TextDim,
                fontSize = 11.sp,
            )
            Spacer(Modifier.weight(1f))
            ScopeKey(
                "SCOPE",
                onClick = onScope,
                height = 30.dp,
                fontSize = 9.sp,
                textColor = ScopeColors.Run,
                modifier = Modifier.width(76.dp),
            )
        }

        Row(
            Modifier.fillMaxWidth(),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(8.dp),
        ) {
            ScopeKey(
                "−",
                onClick = { stepFrequency(-1) },
                height = 64.dp,
                fontSize = 24.sp,
                modifier = Modifier.weight(1f),
            )
            Box(
                Modifier
                    .weight(2.6f)
                    .height(64.dp)
                    .clip(RoundedCornerShape(6.dp))
                    .background(ScopeColors.Background)
                    .border(1.dp, ScopeColors.Frame, RoundedCornerShape(6.dp)),
                contentAlignment = Alignment.Center,
            ) {
                Text(
                    formatValue(frequency, "Hz"),
                    color = ScopeColors.Text,
                    fontSize = 32.sp,
                    lineHeight = 36.sp,
                    fontFamily = FontFamily.Monospace,
                    maxLines = 1,
                )
            }
            ScopeKey(
                "+",
                onClick = { stepFrequency(1) },
                height = 64.dp,
                fontSize = 24.sp,
                modifier = Modifier.weight(1f),
            )
        }

        Box(
            Modifier
                .fillMaxWidth()
                .weight(1f)
                .clip(RoundedCornerShape(6.dp))
                .background(ScopeColors.Background)
                .border(1.dp, ScopeColors.Frame, RoundedCornerShape(6.dp)),
        ) {
            WavePreview(shape, duty)
        }

        for (row in GenShapeList.chunked(3)) {
            Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                for (entry in row) {
                    ScopeKey(
                        entry.label,
                        onClick = { setShape(entry.command) },
                        active = entry.command == shape,
                        activeColor = ScopeColors.Run,
                        activeText = ScopeColors.ActiveText,
                        activeEdge = ScopeColors.Run,
                        height = 40.dp,
                        fontSize = 9.sp,
                        modifier = Modifier.weight(1f),
                    )
                }
            }
        }

        if (square) {
            Row(
                Modifier.fillMaxWidth(),
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.spacedBy(8.dp),
            ) {
                Text(
                    "DUTY",
                    color = ScopeColors.TextDim,
                    fontSize = 9.sp,
                    fontWeight = FontWeight.Bold,
                    modifier = Modifier.width(42.dp),
                )
                ScopeKey(
                    "−",
                    onClick = { stepDuty(-1) },
                    height = 40.dp,
                    fontSize = 18.sp,
                    modifier = Modifier.weight(1f),
                )
                Text(
                    formatPercent(duty),
                    color = ScopeColors.Text,
                    fontSize = 12.sp,
                    fontFamily = FontFamily.Monospace,
                    maxLines = 1,
                )
                ScopeKey(
                    "+",
                    onClick = { stepDuty(1) },
                    height = 40.dp,
                    fontSize = 18.sp,
                    modifier = Modifier.weight(1f),
                )
            }
        }

        ScopeKey(
            if (output) "OUTPUT ON" else "OUTPUT OFF",
            onClick = { commands.command("generator.set", JSONObject().put("output", !output)) },
            active = output,
            activeColor = ScopeColors.Run,
            activeText = ScopeColors.ActiveText,
            activeEdge = ScopeColors.Run,
            height = 46.dp,
            fontSize = 10.sp,
            modifier = Modifier.fillMaxWidth(),
        )

        if (virtual) {
            Row(
                Modifier.fillMaxWidth(),
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.spacedBy(8.dp),
            ) {
                Text(
                    "PROBE",
                    color = ScopeColors.TextDim,
                    fontSize = 9.sp,
                    fontWeight = FontWeight.Bold,
                    modifier = Modifier.width(42.dp),
                )
                ScopeKey(
                    "CH1",
                    onClick = { onCouple(1, 1 !in coupled) },
                    active = 1 in coupled,
                    activeColor = ScopeColors.Channel1,
                    activeText = ScopeColors.ActiveText,
                    activeEdge = ScopeColors.Channel1,
                    height = 40.dp,
                    fontSize = 10.sp,
                    modifier = Modifier.weight(1f),
                )
                ScopeKey(
                    "CH2",
                    onClick = { onCouple(2, 2 !in coupled) },
                    active = 2 in coupled,
                    activeColor = ScopeColors.Channel2,
                    activeText = ScopeColors.ActiveText,
                    activeEdge = ScopeColors.Channel2,
                    height = 40.dp,
                    fontSize = 10.sp,
                    modifier = Modifier.weight(1f),
                )
            }
            Text(
                if (coupled.isEmpty()) "Tap CH1 or CH2 to let a probe follow the generator output."
                else "A coupled channel follows the generator output.",
                color = ScopeColors.TextDim,
                fontSize = 9.sp,
                lineHeight = 11.sp,
                maxLines = 2,
            )
        }

        Text(
            message ?: if (virtual) "The probe follows the generator at once. The scope shows the result."
            else "The meter confirms every setting. SCOPE returns to the trace.",
            color = ScopeColors.TextDim,
            fontSize = 9.sp,
            lineHeight = 11.sp,
            maxLines = 2,
        )
    }
}

@Composable
private fun WavePreview(shape: String?, duty: Double) {
    Canvas(Modifier.fillMaxSize().padding(horizontal = 10.dp, vertical = 14.dp)) {
        if (size.width <= 0f || size.height <= 0f) return@Canvas
        val count = 240
        val path = Path()
        for (i in 0 until count) {
            val level = generatorWave(shape, duty, i.toDouble() / (count - 1) * 2.0)
            val x = i * size.width / (count - 1)
            val y = size.height * (0.9 - level * 0.8)
            if (i == 0) path.moveTo(x, y.toFloat()) else path.lineTo(x, y.toFloat())
        }
        drawPath(path, ScopeColors.Run, style = Stroke(width = 2f))
    }
}
