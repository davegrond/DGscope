package nl.dgscope.remote.panel

import nl.dgscope.remote.panelText
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.runtime.key
import androidx.compose.foundation.selection.selectable
import androidx.compose.foundation.selection.selectableGroup
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.semantics.selected
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import nl.dgscope.remote.ChannelColourChoices
import nl.dgscope.remote.GridLevelMax
import nl.dgscope.remote.GridLevelMin
import nl.dgscope.remote.Palette
import nl.dgscope.remote.Palettes
import nl.dgscope.remote.ScopeColors
import nl.dgscope.remote.ScopeKey

/** Tabs stay visible even when large accessibility fonts require scrolling. */
@Composable
fun PanelSettings(
    language: String,
    onLanguage: (String) -> Unit,
    host: String,
    version: String,
    update: AppUpdate?,
    checking: Boolean,
    installing: Int?,
    installNote: String?,
    onTheme: (Int) -> Unit,
    grid: Int,
    axis: Int,
    onGrid: (Int) -> Unit,
    onAxis: (Int) -> Unit,
    channel1: Color?,
    channel2: Color?,
    onChannelColor: (Int, Color?) -> Unit,
    onConnect: () -> Unit,
    onScan: () -> Unit,
    onCheck: () -> Unit,
    onInstall: () -> Unit,
    onClose: () -> Unit,
) {
    Box(Modifier.fillMaxSize().background(ScopeColors.Background)) {
        Column(
            Modifier.fillMaxSize().padding(horizontal = 12.dp).padding(top = 10.dp, bottom = 12.dp),
            verticalArrangement = Arrangement.spacedBy(10.dp),
        ) {
            Row(verticalAlignment = Alignment.CenterVertically) {
                Text(
                    panelText("SETTINGS"),
                    color = ScopeColors.Text,
                    fontSize = 18.sp,
                    fontWeight = FontWeight.Bold,
                )
                Spacer(Modifier.weight(1f))
                ScopeKey(
                    "CLOSE",
                    onClick = onClose,
                    height = 38.dp,
                    fontSize = 11.sp,
                    modifier = Modifier.width(96.dp),
                )
            }

            var tab by rememberSaveable { mutableIntStateOf(0) }
            Row(Modifier.fillMaxWidth().selectableGroup(), horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                listOf("THEMES", "DISPLAY", "SYSTEM").forEachIndexed { index, label ->
                    val active = tab == index
                    val shape = RoundedCornerShape(7.dp)
                    Box(
                        Modifier.weight(1f).height(48.dp).clip(shape)
                            .background(if (active) ScopeColors.KeyOn else ScopeColors.Key)
                            .border(1.dp, if (active) ScopeColors.Led else ScopeColors.KeyEdge, shape)
                            .selectable(active, role = Role.Tab) { tab = index },
                        contentAlignment = Alignment.Center,
                    ) {
                        Text(panelText(label), color = if (active) ScopeColors.KeyOnText else ScopeColors.Text,
                            fontWeight = FontWeight.Bold, fontSize = 11.sp, maxLines = 1)
                    }
                }
            }

            key(tab) {
                Column(
                    Modifier.weight(1f).fillMaxWidth().verticalScroll(rememberScrollState()),
                    verticalArrangement = Arrangement.spacedBy(12.dp),
                ) {
                    when (tab) {
                        0 -> {
                            Block("THEME") {
                                for (indices in Palettes.indices.chunked(4)) {
                                    Row(horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                                        for (index in indices) {
                                            ThemeSwatch(Palettes[index], index == ScopeColors.selected, Modifier.weight(1f)) {
                                                onTheme(index)
                                            }
                                        }
                                        repeat(4 - indices.size) { Spacer(Modifier.weight(1f)) }
                                    }
                                }
                            }
                        }
                        1 -> {
                            // Brightness: the fine grid and the centre X and Y axis.
                            Block("BRIGHTNESS") {
                                LevelRow("GRID", grid, onGrid)
                                LevelRow("X AND Y AXIS", axis, onAxis)
                            }

                            // Channel colours: the theme gives the default, and a pick
                            // here overrides it for the whole app.
                            Block("CHANNEL COLOURS") {
                                ChannelColourRow("CH1", ScopeColors.Channel1, channel1) { onChannelColor(1, it) }
                                ChannelColourRow("CH2", ScopeColors.Channel2, channel2) { onChannelColor(2, it) }
                            }
                        }
                        else -> {
                            Block("LANGUAGE") {
                                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                                    for ((code, name) in listOf("nl" to "Nederlands", "en" to "English")) {
                                        ScopeKey(
                                            name,
                                            onClick = { onLanguage(code) },
                                            active = language == code,
                                            height = 40.dp,
                                            modifier = Modifier.weight(1f),
                                        )
                                    }
                                }
                            }
                            // Link: the address of the PC, or a code from its screen.
                            Block("LINK") {
                                Text(
                                    panelText(host.ifEmpty { "No address yet" }),
                                    color = ScopeColors.Text,
                                    fontSize = 12.sp,
                                    fontFamily = FontFamily.Monospace,
                                    maxLines = 1,
                                    overflow = TextOverflow.Ellipsis,
                                )
                                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                                    ScopeKey(
                                        "CONNECT",
                                        onClick = onConnect,
                                        height = 40.dp,
                                        fontSize = 11.sp,
                                        modifier = Modifier.weight(1f),
                                    )
                                    ScopeKey(
                                        "SCAN QR",
                                        onClick = onScan,
                                        height = 40.dp,
                                        fontSize = 11.sp,
                                        modifier = Modifier.weight(1f),
                                    )
                                }
                            }

                            // About: the installed version and the newest release.
                            Block("ABOUT") {
                                Row(verticalAlignment = Alignment.CenterVertically) {
                                    Text(
                                        panelText("This app: $version"),
                                        color = ScopeColors.Text,
                                        fontSize = 12.sp,
                                        fontFamily = FontFamily.Monospace,
                                    )
                                    Spacer(Modifier.weight(1f))
                                    Text(
                                        panelText(when {
                                            checking -> "Checking…"
                                            update != null -> "New: ${update.latest}"
                                            else -> "Latest version"
                                        }),
                                        color = if (!checking && update != null) ScopeColors.Channel1 else ScopeColors.TextDim,
                                        fontSize = 12.sp,
                                        fontWeight = FontWeight.Bold,
                                        fontFamily = FontFamily.Monospace,
                                    )
                                }
                                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                                    ScopeKey(
                                        "CHECK",
                                        onClick = onCheck,
                                        enabled = !checking,
                                        height = 40.dp,
                                        fontSize = 11.sp,
                                        modifier = Modifier.weight(1f),
                                    )
                                    if (update != null) {
                                        ScopeKey(
                                            when {
                                                installing != null -> "DOWNLOAD $installing%"
                                                else -> "INSTALL ${update.latest}"
                                            },
                                            onClick = onInstall,
                                            enabled = installing == null,
                                            active = installing == null,
                                            activeColor = ScopeColors.Accent,
                                            activeText = ScopeColors.ActiveText,
                                            activeEdge = ScopeColors.Accent,
                                            height = 40.dp,
                                            fontSize = 11.sp,
                                            modifier = Modifier.weight(1f),
                                        )
                                    }
                                }
                                if (installNote != null) {
                                    Text(
                                        panelText(installNote),
                                        color = ScopeColors.Channel1,
                                        fontSize = 11.sp,
                                        lineHeight = 14.sp,
                                    )
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

@Composable
private fun Block(title: String, content: @Composable () -> Unit) {
    Column(
        Modifier
            .fillMaxWidth()
            .clip(RoundedCornerShape(8.dp))
            .background(ScopeColors.Panel)
            .border(1.dp, ScopeColors.PanelEdge, RoundedCornerShape(8.dp))
            .padding(10.dp),
        verticalArrangement = Arrangement.spacedBy(8.dp),
    ) {
        Text(
            panelText(title),
            color = ScopeColors.TextDim,
            fontSize = 10.sp,
            fontWeight = FontWeight.Bold,
            letterSpacing = 1.sp,
        )
        content()
    }
}

/**
 * One brightness line: a name, the value in percent, and a key to go down or
 * up by ten percent.
 */
@Composable
private fun LevelRow(
    title: String,
    percent: Int,
    onStep: (Int) -> Unit,
) {
    Row(
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(8.dp),
    ) {
        Text(
            panelText(title),
            color = ScopeColors.Text,
            fontSize = 11.sp,
            fontWeight = FontWeight.Bold,
            letterSpacing = 0.5.sp,
            modifier = Modifier.weight(1f),
        )
        ScopeKey(
            "\u2212",
            onClick = { onStep(percent - 10) },
            enabled = percent > GridLevelMin,
            height = 36.dp,
            fontSize = 15.sp,
            modifier = Modifier.width(48.dp),
        )
        Text(
            panelText("$percent%"),
            color = ScopeColors.Text,
            fontSize = 12.sp,
            fontFamily = FontFamily.Monospace,
            textAlign = TextAlign.Center,
            modifier = Modifier.width(56.dp),
        )
        ScopeKey(
            "+",
            onClick = { onStep(percent + 10) },
            enabled = percent < GridLevelMax,
            height = 36.dp,
            fontSize = 15.sp,
            modifier = Modifier.width(48.dp),
        )
    }
}

/** One theme in the picker: its screen, both traces and its name. */
@Composable
private fun ThemeSwatch(
    palette: Palette,
    selected: Boolean,
    modifier: Modifier = Modifier,
    onPick: () -> Unit,
) {
    Column(
        modifier
            .clip(RoundedCornerShape(6.dp))
            .background(palette.screen)
            .border(
                if (selected) 2.dp else 1.dp,
                if (selected) palette.channel1 else palette.panelEdge,
                RoundedCornerShape(6.dp),
            )
            .semantics { this.selected = selected }
            .clickable(onClick = onPick)
            .padding(7.dp),
        verticalArrangement = Arrangement.spacedBy(5.dp),
    ) {
        Row(horizontalArrangement = Arrangement.spacedBy(3.dp)) {
            Bar(palette.channel1, Modifier.weight(1f))
            Bar(palette.channel2, Modifier.weight(1f))
        }
        Row(horizontalArrangement = Arrangement.spacedBy(3.dp)) {
            Bar(palette.key, Modifier.weight(1f))
            Bar(palette.accent, Modifier.weight(1f))
        }
        Text(
            panelText(palette.name),
            color = palette.text,
            fontSize = 9.sp,
            fontWeight = FontWeight.Bold,
            maxLines = 1,
        )
    }
}

@Composable
private fun Bar(color: Color, modifier: Modifier = Modifier) {
    Box(modifier.height(6.dp).clip(RoundedCornerShape(2.dp)).background(color))
}

/**
 * The colour of one channel: the colour of the theme, or one of the picks.
 * The choice paints the trace, the corner readout and the channel key.
 */
@Composable
private fun ChannelColourRow(
    title: String,
    ink: Color,
    override: Color?,
    onPick: (Color?) -> Unit,
) {
    Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
        Text(
            panelText(title),
            color = ink,
            fontSize = 11.sp,
            fontWeight = FontWeight.Bold,
            fontFamily = FontFamily.Monospace,
        )
        Row(
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.spacedBy(6.dp),
        ) {
            ScopeKey(
                "THEME",
                onClick = { onPick(null) },
                active = override == null,
                height = 28.dp,
                fontSize = 9.sp,
                modifier = Modifier.width(62.dp),
            )
            ChannelColourChoices.forEach { color ->
                ColourDot(color, override == color) { onPick(color) }
            }
        }
    }
}

/** One colour in the picker; the chosen one carries a bright ring. */
@Composable
private fun ColourDot(color: Color, selected: Boolean, onPick: () -> Unit) {
    Box(
        Modifier
            .size(26.dp)
            .clip(CircleShape)
            .background(color)
            .border(
                if (selected) 3.dp else 1.dp,
                if (selected) ScopeColors.Text else ScopeColors.PanelEdge,
                CircleShape,
            )
            .clickable(onClick = onPick),
    )
}
