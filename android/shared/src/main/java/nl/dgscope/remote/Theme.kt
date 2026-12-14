package nl.dgscope.remote

import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.darkColorScheme
import androidx.compose.material3.lightColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.graphics.Color

/**
 * One colour set for the whole app: the screen, the grid, both traces, the keys
 * and every label. A new set is one more entry in [Palettes]; nothing else has
 * to change.
 */
class Palette(
    val id: String,
    val name: String,
    val screen: Color,
    val panel: Color,
    val panelEdge: Color,
    val frame: Color,
    val grid: Color,
    val gridAxis: Color,
    val text: Color,
    val textDim: Color,
    val channel1: Color,
    val channel2: Color,
    val time: Color,
    val trigger: Color,
    val vdiv: Color,
    val run: Color,
    val warning: Color,
    val accent: Color,
    val button: Color,
    val buttonEdge: Color,
    val key: Color,
    val keyEdge: Color,
    val keyPressed: Color,
    val keyOn: Color,
    val keyOnEdge: Color,
    val keyOnText: Color,
    val led: Color,
    val active: Color,
    val activeText: Color,
)

// Keep the original Android indices stable for existing preferences.
val Palettes: List<Palette> = Palette::class.java.getResourceAsStream("/dgscope-palettes.json")!!.bufferedReader().use {
    val entries = org.json.JSONArray(it.readText())
    List(entries.length()) { index ->
        val entry = entries.getJSONObject(index)
        fun ink(key: String) = Color(android.graphics.Color.parseColor(entry.getString(key)))
        Palette(
            id = entry.getString("id"),
            name = entry.getString("name"),
            screen = ink("screen"),
            panel = ink("panel"),
            panelEdge = ink("panelEdge"),
            frame = ink("frame"),
            grid = ink("grid"),
            gridAxis = ink("gridAxis"),
            text = ink("text"),
            textDim = ink("textDim"),
            channel1 = ink("channel1"),
            channel2 = ink("channel2"),
            time = ink("time"),
            trigger = ink("trigger"),
            vdiv = ink("vdiv"),
            run = ink("run"),
            warning = ink("warning"),
            accent = ink("accent"),
            button = ink("button"),
            buttonEdge = ink("buttonEdge"),
            key = ink("key"),
            keyEdge = ink("keyEdge"),
            keyPressed = ink("keyPressed"),
            keyOn = ink("keyOn"),
            keyOnEdge = ink("keyOnEdge"),
            keyOnText = ink("keyOnText"),
            led = ink("led"),
            active = ink("active"),
            activeText = ink("activeText"),
        )
    }
}

/** The range of the grid and axis brightness, in percent. */
const val GridLevelMin = 50
const val GridLevelMax = 250

/** The brightness both the grid and the axis start with. */
const val GridLevelDefault = 130

/** The colours a channel can take next to the colour of the theme. */
val ChannelColourChoices: List<Color> = listOf(
    Color(0xFFFACC15),
    Color(0xFF2DD4BF),
    Color(0xFF4ADE80),
    Color(0xFFFB923C),
    Color(0xFFE879C9),
    Color(0xFF60A5FA),
    Color(0xFFF8FAFC),
)

/**
 * The colours the scope uses. Every part of the app reads them here, so one
 * change of [palette] repaints the whole screen.
 */
object ScopeColors {
    var palette by mutableStateOf(Palettes.first())
        private set

    /** Brightness of the fine grid, in percent between [GridLevelMin] and [GridLevelMax]. */
    var gridLevel by mutableStateOf(GridLevelDefault)
        private set

    /** Brightness of the centre X and Y axis, in percent. */
    var axisLevel by mutableStateOf(GridLevelDefault)
        private set

    /** A colour picked for channel 1, or null for the colour of the theme. */
    var channel1Override by mutableStateOf<Color?>(null)
        private set

    /** A colour picked for channel 2, or null for the colour of the theme. */
    var channel2Override by mutableStateOf<Color?>(null)
        private set

    fun setChannel1(color: Color?) {
        channel1Override = color
    }

    fun setChannel2(color: Color?) {
        channel2Override = color
    }

    fun setGrid(percent: Int) {
        gridLevel = percent.coerceIn(GridLevelMin, GridLevelMax)
    }

    fun setAxis(percent: Int) {
        axisLevel = percent.coerceIn(GridLevelMin, GridLevelMax)
    }

    /** The place of the chosen set in [Palettes], kept in the app settings. */
    val selected: Int get() = Palettes.indexOf(palette).coerceAtLeast(0)

    fun select(index: Int) {
        palette = Palettes[index.coerceIn(0, Palettes.lastIndex)]
    }

    fun select(id: String) {
        val index = Palettes.indexOfFirst { it.id == id }
        if (index >= 0) select(index)
    }

    val Background get() = palette.screen
    val Panel get() = palette.panel
    val PanelEdge get() = palette.panelEdge
    val Frame get() = palette.frame
    val light get() = palette.id == "white" || palette.id == "warmlight"
    val Grid get() = palette.grid.lit(gridLevel / 100f)
    val GridAxis get() = palette.gridAxis.lit(axisLevel / 100f)
    val Text get() = palette.text
    val TextDim get() = palette.textDim
    val Channel1 get() = channel1Override ?: palette.channel1
    val Channel2 get() = channel2Override ?: palette.channel2
    val Time get() = palette.time
    val Trigger get() = palette.trigger
    val Vdiv get() = palette.vdiv
    val Run get() = palette.run
    val Warning get() = palette.warning
    val Accent get() = palette.accent
    val Button get() = palette.button
    val ButtonEdge get() = palette.buttonEdge
    val Key get() = palette.key
    val KeyEdge get() = palette.keyEdge
    val KeyPressed get() = palette.keyPressed
    val KeyOn get() = palette.keyOn
    val KeyOnEdge get() = palette.keyOnEdge
    val KeyOnText get() = palette.keyOnText
    val Led get() = palette.led
    val Active get() = palette.active
    val ActiveText get() = palette.activeText
}

/** The same colour, lighter or darker by [level]. A level of 1 is the colour itself. */
private fun Color.lit(level: Float): Color =
    if (level == 1f) this
    else if (ScopeColors.light) {
        val target = if (level < 1f) ScopeColors.Background else Color.Black
        androidx.compose.ui.graphics.lerp(this, target, kotlin.math.abs(level - 1f) * 0.45f)
    }
    else copy(
        red = (red * level).coerceIn(0f, 1f),
        green = (green * level).coerceIn(0f, 1f),
        blue = (blue * level).coerceIn(0f, 1f),
    )

@Composable
fun DgscopeTheme(content: @Composable () -> Unit) {
    MaterialTheme(
        colorScheme = (if (ScopeColors.light) lightColorScheme() else darkColorScheme()).copy(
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
