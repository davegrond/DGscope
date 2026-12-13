package nl.dgscope.remote

import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.darkColorScheme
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
    val screen: Color = Color(0xFF000000),
    val panel: Color = Color(0xFF0E1216),
    val panelEdge: Color = Color(0xFF2A323D),
    val frame: Color = Color(0xFF26303B),
    val grid: Color = Color(0xFF1B2431),
    val gridAxis: Color = Color(0xFF37475C),
    val text: Color = Color(0xFFE5E7EB),
    val textDim: Color = Color(0xFF9AA5B1),
    val channel1: Color = Color(0xFFFACC15),
    val channel2: Color = Color(0xFF2DD4BF),
    val time: Color = Color(0xFFEEF8FF),
    val trigger: Color = Color(0xFFFB923C),
    val vdiv: Color = Color(0xFFE879C9),
    val run: Color = Color(0xFF4ADE80),
    val warning: Color = Color(0xFFF87171),
    val accent: Color = Color(0xFFC4B5FD),
    val button: Color = Color(0xFF1B222B),
    val buttonEdge: Color = Color(0xFF2C3642),
    val key: Color = Color(0xFF22303C),
    val keyEdge: Color = Color(0xFF33475A),
    val keyPressed: Color = Color(0xFF1B2836),
    val keyOn: Color = Color(0xFF17566E),
    val keyOnEdge: Color = Color(0xFF4AA8C6),
    val keyOnText: Color = Color(0xFFEAFAFF),
    val led: Color = Color(0xFF5AD0EF),
    val active: Color = Color(0xFFC4B5FD),
    val activeText: Color = Color(0xFF16121F),
)

/** Keep the default first and append new themes: preferences store the index. */
val Palettes: List<Palette> = listOf(
    // The desktop-inspired front panel: a blue-black screen and metal keys.
    Palette(
        id = "night",
        name = "Night",
        screen = Color(0xFF070F18),
        panel = Color(0xFF1B2A36),
        panelEdge = Color(0xFF425563),
        frame = Color(0xFF39505E),
        grid = Color(0xFF1D303E),
        gridAxis = Color(0xFF425C6C),
        text = Color(0xFFE6EEF5),
        textDim = Color(0xFFA9BECF),
        channel1 = Color(0xFFFFD550),
        channel2 = Color(0xFF45DAFA),
        time = Color(0xFFE6F4FF),
        trigger = Color(0xFFFF9A51),
        vdiv = Color(0xFFE498CC),
        run = Color(0xFF67E5A5),
        accent = Color(0xFFC4A8F4),
        button = Color(0xFF263846),
        buttonEdge = Color(0xFF425563),
        key = Color(0xFF263846),
        keyEdge = Color(0xFF506574),
        keyPressed = Color(0xFF1D2D3A),
        led = Color(0xFFB6E8FA),
    ),
    Palette(
        id = "amber",
        name = "Amber",
        screen = Color(0xFF0B0702),
        panel = Color(0xFF16110A),
        panelEdge = Color(0xFF3A2C18),
        frame = Color(0xFF3A2C18),
        grid = Color(0xFF2A2011),
        gridAxis = Color(0xFF4C3A1D),
        text = Color(0xFFF6E7C9),
        textDim = Color(0xFFBDA476),
        channel1 = Color(0xFFFFC24D),
        channel2 = Color(0xFFFF7A45),
        time = Color(0xFFFFF2DC),
        trigger = Color(0xFFFF9E5E),
        vdiv = Color(0xFFFFD0A1),
        run = Color(0xFFD7E36B),
        warning = Color(0xFFFF6B5B),
        accent = Color(0xFFFFD79A),
        button = Color(0xFF1F1810),
        buttonEdge = Color(0xFF3C2E1B),
        key = Color(0xFF2A2115),
        keyEdge = Color(0xFF463522),
        keyPressed = Color(0xFF211A11),
        keyOn = Color(0xFF6B4A16),
        keyOnEdge = Color(0xFFD7A347),
        keyOnText = Color(0xFFFFF3DD),
        led = Color(0xFFFFC861),
        active = Color(0xFFFFD79A),
        activeText = Color(0xFF1B1206),
    ),
    Palette(
        id = "green",
        name = "Green",
        screen = Color(0xFF000A04),
        panel = Color(0xFF08130D),
        panelEdge = Color(0xFF1C3A2A),
        frame = Color(0xFF1C3A2A),
        grid = Color(0xFF12251A),
        gridAxis = Color(0xFF235137),
        text = Color(0xFFD9F7E5),
        textDim = Color(0xFF8FB9A2),
        channel1 = Color(0xFF86FF9E),
        channel2 = Color(0xFFE8FF6B),
        time = Color(0xFFE7FFF1),
        trigger = Color(0xFFB6FF7A),
        vdiv = Color(0xFF6FFFD0),
        run = Color(0xFF7CFFB2),
        warning = Color(0xFFFF8A6B),
        accent = Color(0xFFA8FFC6),
        button = Color(0xFF0E1D15),
        buttonEdge = Color(0xFF25452F),
        key = Color(0xFF14301F),
        keyEdge = Color(0xFF2D5C3C),
        keyPressed = Color(0xFF0F2317),
        keyOn = Color(0xFF1C6B41),
        keyOnEdge = Color(0xFF6BE39B),
        keyOnText = Color(0xFFEFFFF5),
        led = Color(0xFF7CFFB2),
        active = Color(0xFFA8FFC6),
        activeText = Color(0xFF06210F),
    ),
    Palette(
        id = "ocean",
        name = "Ocean",
        screen = Color(0xFF00060E),
        panel = Color(0xFF0A1522),
        panelEdge = Color(0xFF243B52),
        frame = Color(0xFF243B52),
        grid = Color(0xFF122436),
        gridAxis = Color(0xFF2E5478),
        text = Color(0xFFE1ECF7),
        textDim = Color(0xFF93A9BF),
        channel1 = Color(0xFF5AD8FF),
        channel2 = Color(0xFFFFD166),
        time = Color(0xFFE6F6FF),
        trigger = Color(0xFFFF9E5E),
        vdiv = Color(0xFF9CB8FF),
        run = Color(0xFF5CF2B4),
        warning = Color(0xFFFF7A7A),
        accent = Color(0xFF8FC2FF),
        button = Color(0xFF0D1B29),
        buttonEdge = Color(0xFF1F3A52),
        key = Color(0xFF12283A),
        keyEdge = Color(0xFF2A4E6C),
        keyPressed = Color(0xFF0E2131),
        keyOn = Color(0xFF155A78),
        keyOnEdge = Color(0xFF54B8DE),
        keyOnText = Color(0xFFEAF9FF),
        led = Color(0xFF5AD8FF),
        active = Color(0xFF8FC2FF),
        activeText = Color(0xFF061420),
    ),
    Palette(
        id = "mono",
        name = "Mono",
        screen = Color(0xFF050505),
        panel = Color(0xFF101010),
        panelEdge = Color(0xFF343434),
        frame = Color(0xFF343434),
        grid = Color(0xFF1E1E1E),
        gridAxis = Color(0xFF4A4A4A),
        text = Color(0xFFF2F2F2),
        textDim = Color(0xFFA8A8A8),
        channel1 = Color(0xFFFFFFFF),
        channel2 = Color(0xFF9AA0A6),
        time = Color(0xFFFFFFFF),
        trigger = Color(0xFFD0D0D0),
        vdiv = Color(0xFFBDBDBD),
        run = Color(0xFFEDEDED),
        warning = Color(0xFFFF9B9B),
        accent = Color(0xFFD6D6D6),
        button = Color(0xFF1A1A1A),
        buttonEdge = Color(0xFF3A3A3A),
        key = Color(0xFF232323),
        keyEdge = Color(0xFF454545),
        keyPressed = Color(0xFF1B1B1B),
        keyOn = Color(0xFF4A4A4A),
        keyOnEdge = Color(0xFFBDBDBD),
        keyOnText = Color(0xFFFFFFFF),
        led = Color(0xFFEDEDED),
        active = Color(0xFFD6D6D6),
        activeText = Color(0xFF111111),
    ),
    Palette(
        id = "oled",
        name = "OLED",
        screen = Color(0xFF000000),
        panel = Color(0xFF090E10),
        panelEdge = Color(0xFF324048),
        frame = Color(0xFF26353B),
        grid = Color(0xFF152023),
        gridAxis = Color(0xFF3B5359),
        text = Color(0xFFEDFDFB),
        textDim = Color(0xFFA2BDBB),
        channel1 = Color(0xFFFFE376),
        channel2 = Color(0xFF48F7D0),
        time = Color(0xFFF3F8FF),
        trigger = Color(0xFFFF9865),
        vdiv = Color(0xFFFCAADE),
        run = Color(0xFF48EDAB),
        warning = Color(0xFFFF8088),
        accent = Color(0xFF73E4F9),
        button = Color(0xFF10191D),
        buttonEdge = Color(0xFF34434C),
        key = Color(0xFF142126),
        keyEdge = Color(0xFF425761),
        keyPressed = Color(0xFF0A1215),
        keyOn = Color(0xFF115550),
        keyOnEdge = Color(0xFF5FF1D4),
        keyOnText = Color(0xFFEFFFFC),
        led = Color(0xFF72F9DE),
        active = Color(0xFF73E4F9),
        activeText = Color(0xFF041719),
    ),
    Palette(
        id = "plum",
        name = "Plum",
        screen = Color(0xFF08050F),
        panel = Color(0xFF15101F),
        panelEdge = Color(0xFF483958),
        frame = Color(0xFF39304C),
        grid = Color(0xFF261B32),
        gridAxis = Color(0xFF503D66),
        text = Color(0xFFF9F1FF),
        textDim = Color(0xFFC2AFD6),
        channel1 = Color(0xFFFFAC76),
        channel2 = Color(0xFF77E7FA),
        time = Color(0xFFFAF3FF),
        trigger = Color(0xFFFFA444),
        vdiv = Color(0xFFF38BCE),
        run = Color(0xFF71F4BB),
        warning = Color(0xFFFF809B),
        accent = Color(0xFFD5A4FF),
        button = Color(0xFF21172E),
        buttonEdge = Color(0xFF493956),
        key = Color(0xFF291D38),
        keyEdge = Color(0xFF604B75),
        keyPressed = Color(0xFF171020),
        keyOn = Color(0xFF51336F),
        keyOnEdge = Color(0xFFD7ABFF),
        keyOnText = Color(0xFFFBF4FF),
        led = Color(0xFFE0B9FF),
        active = Color(0xFFD5A4FF),
        activeText = Color(0xFF160922),
    ),
    Palette(
        id = "ember",
        name = "Ember",
        screen = Color(0xFF090405),
        panel = Color(0xFF190E11),
        panelEdge = Color(0xFF4B343B),
        frame = Color(0xFF463037),
        grid = Color(0xFF2B191F),
        gridAxis = Color(0xFF63404A),
        text = Color(0xFFFFF0EA),
        textDim = Color(0xFFD9AFA8),
        channel1 = Color(0xFFFF8166),
        channel2 = Color(0xFF6EE7E0),
        time = Color(0xFFFFF7EB),
        trigger = Color(0xFFFFC454),
        vdiv = Color(0xFFF5A3CE),
        run = Color(0xFF8CEFBD),
        warning = Color(0xFFFF6E89),
        accent = Color(0xFFFFB480),
        button = Color(0xFF25161A),
        buttonEdge = Color(0xFF52373F),
        key = Color(0xFF311D21),
        keyEdge = Color(0xFF70474B),
        keyPressed = Color(0xFF1C1014),
        keyOn = Color(0xFF72372B),
        keyOnEdge = Color(0xFFFF936C),
        keyOnText = Color(0xFFFFF7EB),
        led = Color(0xFFFFB488),
        active = Color(0xFFFFB480),
        activeText = Color(0xFF1F0904),
    ),
)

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
    else copy(
        red = (red * level).coerceIn(0f, 1f),
        green = (green * level).coerceIn(0f, 1f),
        blue = (blue * level).coerceIn(0f, 1f),
    )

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
