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
import nl.dgscope.remote.Instrument
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.ScopeCommands
import nl.dgscope.remote.ScopeKey
import nl.dgscope.remote.formatReading
import nl.dgscope.remote.formatValue
import org.json.JSONObject

/** The thirteen DMM functions, in the order SYST:DMM:RES? reports them. */
private data class DmmFunction(val label: String, val unit: String, val key: String = label)

private val DmmFunctions = listOf(
    DmmFunction("V DC", "V"),
    DmmFunction("V AC", "V"),
    DmmFunction("Resistance", "Ω", "Ω"),
    DmmFunction("Continuity", "Ω", "CONT"),
    DmmFunction("Diode", "V", "DIODE"),
    DmmFunction("Capacitance", "F", "CAP"),
    DmmFunction("A DC", "A"),
    DmmFunction("A AC", "A"),
    DmmFunction("mV DC", "V"),
    DmmFunction("mV AC", "V"),
    DmmFunction("mA DC", "A"),
    DmmFunction("mA AC", "A"),
    DmmFunction("Temperature", "°C", "TEMP"),
)

private val HealthText = listOf(
    "", "NO DATA", "BUSY", "INVALID VALUE", "NOT SUPPORTED",
    "INVALID PACKET", "OVERLOAD", "STALE", "I/O ERROR",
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
            Text(spec?.label ?: "waiting for the meter", color = ScopeColors.TextDim, fontSize = 11.sp)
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
            message ?: "DMM on the meter. The function, AUTO, HOLD and REL work at once.",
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

