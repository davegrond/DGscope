package nl.dgscope.remote.panel

import android.content.Context
import androidx.compose.runtime.Composable
import androidx.compose.runtime.remember
import androidx.compose.ui.graphics.toArgb
import androidx.compose.ui.platform.LocalContext
import nl.dgscope.remote.ConnectPanel
import nl.dgscope.remote.ScanPanel
import nl.dgscope.remote.ScopeColors

/** The address dialog and the QR scanner, in the order the app opens them. */
@Composable
fun PanelConnectOverlays(
    host: String,
    showConnect: Boolean,
    showScan: Boolean,
    onHost: (String) -> Unit,
    onConnect: () -> Unit,
    onOpenScan: () -> Unit,
    onCloseConnect: () -> Unit,
    onScanned: (String) -> Unit,
    onCloseScan: () -> Unit,
) {
    if (showConnect) {
        ConnectPanel(
            host = host,
            onHostChange = onHost,
            onScan = onOpenScan,
            onConnect = onConnect,
            onClose = onCloseConnect,
        )
    }

    if (showScan) {
        ScanPanel(
            onCode = onScanned,
            onClose = onCloseScan,
        )
    }
}

/**
 * The settings screen and the choices it keeps. A theme, a brightness or a
 * channel colour lands in the app and in the same preferences, so it survives
 * a restart.
 */
@Composable
fun PanelSettingsOverlay(
    language: String,
    onLanguage: (String) -> Unit,
    host: String,
    update: AppUpdate?,
    checking: Boolean,
    installing: Int?,
    installNote: String?,
    onCheck: () -> Unit,
    onInstall: () -> Unit,
    onConnect: () -> Unit,
    onScan: () -> Unit,
    onClose: () -> Unit,
) {
    val context = LocalContext.current
    val prefs = remember { context.getSharedPreferences("dgscope", Context.MODE_PRIVATE) }

    PanelSettings(
        language = language,
        onLanguage = onLanguage,
        host = host,
        version = remember { UpdateCheck.installed(context) },
        update = update,
        checking = checking,
        installing = installing,
        installNote = installNote,
        onTheme = { index ->
            ScopeColors.select(index)
            prefs.edit().putInt("theme", index).apply()
        },
        grid = ScopeColors.gridLevel,
        axis = ScopeColors.axisLevel,
        onGrid = { percent ->
            ScopeColors.setGrid(percent)
            prefs.edit().putInt("grid", ScopeColors.gridLevel).apply()
        },
        onAxis = { percent ->
            ScopeColors.setAxis(percent)
            prefs.edit().putInt("axis", ScopeColors.axisLevel).apply()
        },
        channel1 = ScopeColors.channel1Override,
        channel2 = ScopeColors.channel2Override,
        onChannelColor = { channel, color ->
            if (channel == 1) ScopeColors.setChannel1(color) else ScopeColors.setChannel2(color)
            val key = if (channel == 1) "channel1Color" else "channel2Color"
            prefs.edit().putInt(key, color?.toArgb() ?: 0).apply()
        },
        onConnect = onConnect,
        onScan = onScan,
        onCheck = onCheck,
        onInstall = onInstall,
        onClose = onClose,
    )
}
