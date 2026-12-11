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
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.mutableStateListOf
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import nl.dgscope.remote.GenLadder
import nl.dgscope.remote.Instrument
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.ScopeCommands
import nl.dgscope.remote.ScopeKey
import nl.dgscope.remote.formatReading
import nl.dgscope.remote.formatValue
import nl.dgscope.remote.ladderStep
import org.json.JSONObject
import kotlin.math.PI
import kotlin.math.abs
import kotlin.math.sin

/** The thirteen DMM functions, in the order SYST:DMM:RES? reports them. */
private data class DmmFunction(val label: String, val unit: String, val key: String = label)

private val DmmFunctions = listOf(
    DmmFunction("V DC", "V"),
    DmmFunction("V AC", "V"),
    DmmFunction("Weerstand", "Ω", "Ω"),
    DmmFunction("Continuïteit", "Ω", "CONT"),
    DmmFunction("Diode", "V", "DIODE"),
    DmmFunction("Capaciteit", "F", "CAP"),
    DmmFunction("A DC", "A"),
    DmmFunction("A AC", "A"),
    DmmFunction("mV DC", "V"),
    DmmFunction("mV AC", "V"),
    DmmFunction("mA DC", "A"),
    DmmFunction("mA AC", "A"),
    DmmFunction("Temperatuur", "°C", "TEMP"),
)

private val HealthText = listOf(
    "", "GEEN DATA", "BEZIG", "ONGELDIGE WAARDE", "NIET ONDERSTEUND",
    "ONGELDIG PAKKET", "OVERBELASTING", "VEROUDERD", "I/O-FOUT",
)

/**
 * The multimeter as its own screen: one large reading, the function, the
 * flags and a short trend. The meter picks the mode; the phone follows it, and
 * its own function and range keys switch the meter.
 */
@Composable
fun PanelDmm(
    instrument: Instrument?,
    commands: ScopeCommands,
    message: String?,
    onScope: () -> Unit,
    modifier: Modifier = Modifier,
) {
    val dmm = instrument?.dmm
    val spec = dmm?.function?.let { DmmFunctions.getOrNull(it) }
    val oddHealth = dmm != null && dmm.health != 0 && dmm.health != 6
    val value = when {
        dmm == null || dmm.function < 0 -> "–"
        dmm.health == 6 -> "OL"
        dmm.valid -> formatReading(dmm.value, spec?.unit ?: "")
        else -> "–"
    }
    val health = HealthText.getOrNull(dmm?.health ?: -1).orEmpty()

    // A short history makes a drifting reading visible at a glance. It holds
    // the last 180 values, newest on the right.
    val history = remember { mutableStateListOf<Float>() }
    LaunchedEffect(dmm?.seq, dmm?.value, dmm?.valid) {
        if (dmm?.valid == true && dmm.value.isFinite()) {
            history.add(dmm.value.toFloat())
            while (history.size > 180) history.removeAt(0)
        }
    }

    Column(
        modifier.fillMaxSize().padding(horizontal = 14.dp, vertical = 6.dp),
        verticalArrangement = Arrangement.spacedBy(10.dp),
    ) {
        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            Text("MULTIMETER", color = ScopeColors.Accent, fontSize = 12.sp, fontWeight = FontWeight.Bold)
            Text(spec?.label ?: "wachten op de meter", color = ScopeColors.TextDim, fontSize = 11.sp)
            Spacer(Modifier.weight(1f))
            if (health.isNotEmpty()) {
                Text(health, color = ScopeColors.Warning, fontSize = 10.sp, fontWeight = FontWeight.Bold)
            }
        }

        Box(
            Modifier
                .fillMaxWidth()
                .height(132.dp)
                .clip(RoundedCornerShape(6.dp))
                .background(ScopeColors.Background)
                .border(1.dp, ScopeColors.Frame, RoundedCornerShape(6.dp)),
            contentAlignment = Alignment.Center,
        ) {
            Text(
                value,
                color = if (oddHealth) ScopeColors.Warning else ScopeColors.Text,
                fontSize = 44.sp,
                lineHeight = 50.sp,
                fontFamily = FontFamily.Monospace,
                maxLines = 1,
                textAlign = TextAlign.Center,
            )
        }

        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            Flag("AUTO", dmm?.autoRange == true)
            Flag("HOLD", dmm?.hold == true)
            Flag("REL", dmm?.rel == true)
            Spacer(Modifier.weight(1f))
            if (dmm != null && dmm.quantity == 5 && dmm.secondary.isFinite()) {
                Text(formatValue(dmm.secondary, "Hz"), color = ScopeColors.TextDim, fontSize = 12.sp, fontFamily = FontFamily.Monospace)
            }
        }

        Box(
            Modifier
                .fillMaxWidth()
                .weight(1f)
                .clip(RoundedCornerShape(6.dp))
                .background(ScopeColors.Background)
                .border(1.dp, ScopeColors.Frame, RoundedCornerShape(6.dp))
                .padding(8.dp),
        ) {
            Trend(history)
        }

        // The meter's own function keys, in the same order as its display.
        for (row in DmmFunctions.chunked(4)) {
            Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                for (function in row) {
                    val index = DmmFunctions.indexOf(function)
                    ScopeKey(
                        function.key,
                        onClick = {
                            commands.command("dmm.set", JSONObject().put("function", index))
                        },
                        active = dmm?.function == index,
                        activeColor = ScopeColors.Accent,
                        activeText = ScopeColors.ActiveText,
                        activeEdge = ScopeColors.Accent,
                        height = 38.dp,
                        fontSize = 8.sp,
                        modifier = Modifier.weight(1f),
                    )
                }
                repeat(4 - row.size) { Spacer(Modifier.weight(1f)) }
            }
        }

        Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            ScopeKey(
                "AUTO",
                onClick = { commands.command("dmm.set", JSONObject().put("auto", !(dmm?.autoRange ?: false))) },
                active = dmm?.autoRange == true,
                height = 46.dp,
                modifier = Modifier.weight(1f),
            )
            ScopeKey(
                "HOLD",
                onClick = { commands.command("dmm.set", JSONObject().put("hold", !(dmm?.hold ?: false))) },
                active = dmm?.hold == true,
                activeColor = ScopeColors.Accent,
                activeText = ScopeColors.ActiveText,
                height = 46.dp,
                modifier = Modifier.weight(1f),
            )
            ScopeKey(
                "REL",
                onClick = { commands.command("dmm.set", JSONObject().put("rel", !(dmm?.rel ?: false))) },
                active = dmm?.rel == true,
                activeColor = ScopeColors.Accent,
                activeText = ScopeColors.ActiveText,
                height = 46.dp,
                modifier = Modifier.weight(1f),
            )
            ScopeKey(
                "SCOPE",
                onClick = onScope,
                height = 46.dp,
                fontSize = 9.sp,
                textColor = ScopeColors.Accent,
                modifier = Modifier.weight(1f),
            )
        }

        Text(
            message ?: "DMM op de meter. De functie, AUTO, HOLD en REL werken direct.",
            color = ScopeColors.TextDim,
            fontSize = 9.sp,
            lineHeight = 11.sp,
            maxLines = 2,
        )
    }
}

@Composable
private fun Flag(label: String, on: Boolean) {
    Text(
        label,
        color = if (on) ScopeColors.ActiveText else ScopeColors.TextDim,
        fontSize = 9.sp,
        fontWeight = FontWeight.Bold,
        modifier = Modifier
            .clip(RoundedCornerShape(3.dp))
            .background(if (on) ScopeColors.Accent else ScopeColors.Button)
            .padding(horizontal = 6.dp, vertical = 3.dp),
    )
}

@Composable
private fun Trend(values: List<Float>) {
    Canvas(Modifier.fillMaxSize()) {
        if (size.width <= 0f || size.height <= 0f) return@Canvas
        if (values.size < 2) return@Canvas
        var low = values[0]
        var high = values[0]
        for (v in values) {
            if (v < low) low = v
            if (v > high) high = v
        }
        if (high - low < 1e-9f) {
            high += 0.5f
            low -= 0.5f
        }
        val pad = (high - low) * 0.1f
        low -= pad
        high += pad
        val path = Path()
        val count = values.size
        for (i in 0 until count) {
            val x = i * size.width / (count - 1)
            val y = size.height - (values[i] - low) / (high - low) * size.height
            if (i == 0) path.moveTo(x, y) else path.lineTo(x, y)
        }
        drawPath(path, ScopeColors.Channel2, style = Stroke(width = 2f))
    }
}

private data class GenFunction(val command: String, val label: String)

private val GenFunctions = listOf(
    GenFunction("SIN", "Sinus"),
    GenFunction("SQU", "Blokgolf"),
    GenFunction("TRI", "Driehoek"),
    GenFunction("HALF", "Halve sinus"),
    GenFunction("POS", "Positieve sinus"),
    GenFunction("RAMP", "Zaagtand"),
)

/**
 * The generator as its own screen. It shows what the meter confirms and lets
 * the phone step the frequency, walk the shapes and switch the output.
 */
@Composable
fun PanelGen(
    instrument: Instrument?,
    commands: ScopeCommands,
    message: String?,
    modifier: Modifier = Modifier,
) {
    val gen = instrument?.gen
    val shape = gen?.shape?.uppercase()
    val spec = GenFunctions.firstOrNull { it.command == shape }
    val frequency = gen?.frequency
    val duty = gen?.duty
    val output = gen?.output == true

    Column(
        modifier.fillMaxSize().padding(horizontal = 14.dp, vertical = 6.dp),
        verticalArrangement = Arrangement.spacedBy(10.dp),
    ) {
        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            Text("GENERATOR", color = ScopeColors.Run, fontSize = 12.sp, fontWeight = FontWeight.Bold)
            Text(
                spec?.label ?: (shape ?: "wachten op de meter"),
                color = ScopeColors.TextDim,
                fontSize = 11.sp,
            )
            Spacer(Modifier.weight(1f))
            Text(
                if (output) "UITGANG AAN" else "UITGANG UIT",
                color = if (output) ScopeColors.Run else ScopeColors.TextDim,
                fontSize = 10.sp,
                fontWeight = FontWeight.Bold,
            )
        }

        Box(
            Modifier
                .fillMaxWidth()
                .height(132.dp)
                .clip(RoundedCornerShape(6.dp))
                .background(ScopeColors.Background)
                .border(1.dp, ScopeColors.Frame, RoundedCornerShape(6.dp)),
            contentAlignment = Alignment.Center,
        ) {
            Text(
                formatValue(frequency, "Hz"),
                color = ScopeColors.Text,
                fontSize = 40.sp,
                lineHeight = 46.sp,
                fontFamily = FontFamily.Monospace,
                maxLines = 1,
            )
        }

        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            Text("GOLF", color = ScopeColors.TextDim, fontSize = 9.sp, fontWeight = FontWeight.Bold)
            Text(spec?.label ?: "–", color = ScopeColors.Text, fontSize = 12.sp)
            Spacer(Modifier.weight(1f))
            if (shape == "SQU" || shape == "SQUARE") {
                Text("DUTY " + formatValue(duty, "%"), color = ScopeColors.TextDim, fontSize = 11.sp, fontFamily = FontFamily.Monospace)
            }
            Text(
                if (output) "AAN" else "UIT",
                color = if (output) ScopeColors.Run else ScopeColors.TextDim,
                fontSize = 11.sp,
                fontWeight = FontWeight.Bold,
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
            WavePreview(shape, duty ?: 50.0)
        }

        Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            ScopeKey(
                "GOLF",
                onClick = {
                    val index = GenFunctions.indexOfFirst { it.command == shape }
                    val next = GenFunctions[(index + 1).mod(GenFunctions.size)].command
                    commands.command("generator.set", JSONObject().put("shape", next))
                },
                height = 46.dp,
                fontSize = 10.sp,
                modifier = Modifier.weight(1f),
            )
            ScopeKey(
                "−",
                onClick = {
                    val next = ladderStep(frequency ?: 1000.0, -1, GenLadder)
                    commands.command("generator.set", JSONObject().put("frequency", next))
                },
                height = 46.dp,
                fontSize = 18.sp,
                modifier = Modifier.weight(1f),
            )
            ScopeKey(
                "+",
                onClick = {
                    val next = ladderStep(frequency ?: 1000.0, 1, GenLadder)
                    commands.command("generator.set", JSONObject().put("frequency", next))
                },
                height = 46.dp,
                fontSize = 18.sp,
                modifier = Modifier.weight(1f),
            )
            ScopeKey(
                if (output) "UIT" else "AAN",
                onClick = { commands.command("generator.set", JSONObject().put("output", !output)) },
                active = output,
                activeColor = ScopeColors.Run,
                activeText = ScopeColors.ActiveText,
                height = 46.dp,
                fontSize = 10.sp,
                modifier = Modifier.weight(1f),
            )
        }

        Text(
            message ?: "De meter bevestigt elke instelling. Zet hem op de meter in SCOP voor de scoop.",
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
        val dutyShare = (duty / 100.0).coerceIn(0.01, 0.99)
        for (i in 0 until count) {
            val cycle = (i.toDouble() / (count - 1) * 2.0) % 1.0
            val level = when (shape) {
                "SQU" -> if (cycle < dutyShare) 1.0 else 0.0
                "TRI" -> 1.0 - abs(2.0 * cycle - 1.0)
                "HALF" -> if (cycle < 0.5) sin(PI * cycle * 2.0) else 0.0
                "POS" -> 0.5 + 0.5 * sin(2.0 * PI * cycle)
                "RAMP" -> cycle
                else -> 0.5 + 0.5 * sin(2.0 * PI * cycle)
            }
            val x = i * size.width / (count - 1)
            val y = size.height * (0.9 - level * 0.8)
            if (i == 0) path.moveTo(x, y.toFloat()) else path.lineTo(x, y.toFloat())
        }
        drawPath(path, ScopeColors.Run, style = Stroke(width = 2f))
    }
}
