package nl.dgscope.remote

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.gestures.detectDragGestures
import androidx.compose.foundation.gestures.detectTapGestures
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.StrokeJoin
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp

/** The chalk and the eraser. */
enum class ChalkTool { Chalk, Eraser }

/**
 * Notes on the picture, in chalk, with an eraser. The caller stops the meter
 * before this opens, so the trace under the chalk no longer moves. Every
 * stroke is a list of points; the eraser cuts points out and keeps what is
 * left as separate strokes.
 */
@Composable
fun ChalkBoard(onDone: () -> Unit, modifier: Modifier = Modifier) {
    var tool by remember { mutableStateOf(ChalkTool.Chalk) }
    var strokes by remember { mutableStateOf<List<List<Offset>>>(emptyList()) }
    val eraseRadius = with(LocalDensity.current) { 20.dp.toPx() }

    Box(
        modifier
            .background(Color(0x1A000000))
            .pointerInput(Unit) { detectTapGestures { } },
    ) {
        Canvas(
            Modifier
                .fillMaxSize()
                .pointerInput(tool) {
                    detectDragGestures(
                        onDragStart = { start ->
                            if (tool == ChalkTool.Chalk)
                                strokes = strokes + listOf(listOf(start))
                        },
                        onDrag = { change, _ ->
                            change.consume()
                            val point = change.position
                            strokes = when {
                                tool == ChalkTool.Chalk && strokes.isNotEmpty() ->
                                    strokes.dropLast(1) + listOf(strokes.last() + point)
                                tool == ChalkTool.Eraser -> eraseAt(strokes, point, eraseRadius)
                                else -> strokes
                            }
                        },
                    )
                },
        ) {
            val thin = 2.6.dp.toPx()
            for (stroke in strokes) {
                if (stroke.size == 1) {
                    drawCircle(Color(0xB3F4F7F6), radius = thin * 1.4f, center = stroke[0])
                    drawCircle(Color(0xFFF4F7F6), radius = thin * 0.7f, center = stroke[0])
                    continue
                }
                val path = Path().apply {
                    moveTo(stroke[0].x, stroke[0].y)
                    for (index in 1 until stroke.size) lineTo(stroke[index].x, stroke[index].y)
                }
                drawPath(path, Color(0x33F4F7F6), style = Stroke(thin * 2.9f, cap = StrokeCap.Round, join = StrokeJoin.Round))
                drawPath(path, Color(0x55F4F7F6), style = Stroke(thin * 1.8f, cap = StrokeCap.Round, join = StrokeJoin.Round))
                drawPath(path, Color(0xFFF4F7F6), style = Stroke(thin, cap = StrokeCap.Round, join = StrokeJoin.Round))
            }
        }

        Row(
            Modifier
                .align(Alignment.BottomEnd)
                .padding(10.dp)
                .clip(RoundedCornerShape(8.dp))
                .background(Color(0xEB0C141C))
                .border(1.dp, ScopeColors.KeyEdge, RoundedCornerShape(8.dp))
                .padding(6.dp),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(6.dp),
        ) {
            ChalkKey("✎", tool == ChalkTool.Chalk) { tool = ChalkTool.Chalk }
            ChalkKey("⌫", tool == ChalkTool.Eraser) { tool = ChalkTool.Eraser }
            ChalkKey("×", false) { strokes = emptyList() }
            Text(panelText("chalk · eraser"), color = ScopeColors.TextDim, fontSize = 9.sp, modifier = Modifier.padding(horizontal = 3.dp))
            ChalkKey("DONE", false, width = 70.dp) { onDone() }
        }
    }
}

@Composable
private fun ChalkKey(text: String, on: Boolean, width: Dp = 38.dp, onClick: () -> Unit) {
    Box(
        Modifier
            .width(width)
            .height(30.dp)
            .clip(RoundedCornerShape(5.dp))
            .background(if (on) Color(0xFF2B3A46) else Color(0xFF1B242D))
            .border(1.dp, if (on) Color(0xFFF2F6F5) else ScopeColors.KeyEdge, RoundedCornerShape(5.dp))
            .clickable(onClick = onClick),
        contentAlignment = Alignment.Center,
    ) {
        Text(panelText(text), color = if (on) Color.White else ScopeColors.Text, fontSize = 11.sp, fontWeight = FontWeight.Bold)
    }
}

private fun eraseAt(strokes: List<List<Offset>>, point: Offset, radius: Float): List<List<Offset>> {
    val out = mutableListOf<List<Offset>>()
    for (stroke in strokes) {
        var current = mutableListOf<Offset>()
        for (sample in stroke) {
            if ((sample - point).getDistance() <= radius) {
                if (current.size >= 2) out.add(current)
                current = mutableListOf()
            } else {
                current.add(sample)
            }
        }
        if (current.size >= 2) out.add(current)
    }
    return out
}
