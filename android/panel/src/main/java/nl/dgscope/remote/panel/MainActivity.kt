package nl.dgscope.remote.panel

import android.content.pm.ActivityInfo
import android.content.res.Configuration
import android.os.LocaleList
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.platform.LocalConfiguration
import androidx.compose.ui.platform.LocalResources
import java.util.Locale
import android.os.Build
import android.os.Bundle
import android.view.View
import android.view.WindowManager
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.compose.ui.graphics.Color
import androidx.core.view.WindowCompat
import androidx.core.view.WindowInsetsCompat
import androidx.core.view.WindowInsetsControllerCompat
import nl.dgscope.remote.DgscopeTheme
import nl.dgscope.remote.ScopeColors

/**
 * The phone as the front panel of the meter: portrait, no system bars, and
 * the screen stays on. Both the start and the close play the tube.
 */
class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        // The panel owns the whole screen, also the strip where the status bar
        // sits. The bars stay hidden and come back on a swipe.
        WindowCompat.setDecorFitsSystemWindows(window, false)
        extendIntoCutout()
        requestedOrientation = ActivityInfo.SCREEN_ORIENTATION_SENSOR_PORTRAIT
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        hideSystemBars()
        // The window has no focus yet on the first call; repeat it after the
        // first layout so the bars do not stay on screen at the start.
        window.decorView.post { hideSystemBars() }
        // The chosen colours come back before the first frame is drawn.
        val prefs = getSharedPreferences("dgscope", MODE_PRIVATE)
        if (prefs.contains("theme")) ScopeColors.select(prefs.getInt("theme", 0))
        else ScopeColors.select("standard")
        // Emulator captures can choose a palette without writing user settings.
        val preview = intent.getStringExtra("previewTheme")?.takeIf {
            Build.HARDWARE == "ranchu" || Build.HARDWARE == "goldfish"
        }
        preview?.let { ScopeColors.select(it) }
        ScopeColors.setGrid(prefs.getInt("grid", nl.dgscope.remote.GridLevelDefault))
        ScopeColors.setAxis(prefs.getInt("axis", nl.dgscope.remote.GridLevelDefault))
        ScopeColors.setChannel1(storedColour(prefs.getInt("channel1Color", 0)))
        ScopeColors.setChannel2(storedColour(prefs.getInt("channel2Color", 0)))
        if (preview != null) {
            ScopeColors.setChannel1(null)
            ScopeColors.setChannel2(null)
        }
        setContent {
            val configuration = LocalConfiguration.current
            var language by remember {
                mutableStateOf(prefs.getString("language", null)?.takeIf { it == "nl" || it == "en" }
                    ?: if (configuration.locales[0].language == "nl") "nl" else "en")
            }
            val localized = remember(configuration, language) {
                Configuration(configuration).apply { setLocales(LocaleList(Locale.forLanguageTag(language))) }
            }
            val localizedResources = remember(localized) { createConfigurationContext(localized).resources }
            CompositionLocalProvider(
                LocalConfiguration provides localized,
                LocalResources provides localizedResources,
            ) {
                DgscopeTheme {
                    PanelApp(preview != null, language) { chosen ->
                        prefs.edit().putString("language", chosen).apply()
                        language = chosen
                    }
                }
            }
        }
    }

    override fun onResume() {
        super.onResume()
        hideSystemBars()
    }

    override fun onWindowFocusChanged(hasFocus: Boolean) {
        super.onWindowFocusChanged(hasFocus)
        if (hasFocus) hideSystemBars()
    }

    /** Let the panel draw in the strip of the camera hole at the top edge. */
    private fun extendIntoCutout() {
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.P) return
        window.attributes = window.attributes.apply {
            layoutInDisplayCutoutMode =
                WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES
        }
    }

    /** A stored ARGB colour, or null for the colour of the theme. */
    private fun storedColour(argb: Int): Color? = if (argb == 0) null else Color(argb)

    private fun hideSystemBars() {
        val bars = WindowInsetsControllerCompat(window, window.decorView)
        bars.systemBarsBehavior =
            WindowInsetsControllerCompat.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE
        bars.hide(WindowInsetsCompat.Type.systemBars())
        // Some phones keep the bars when only the modern call is used. The
        // sticky flags bring the same immersive mode back there.
        @Suppress("DEPRECATION")
        window.decorView.systemUiVisibility = (
            View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                or View.SYSTEM_UI_FLAG_FULLSCREEN
                or View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                or View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                or View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                or View.SYSTEM_UI_FLAG_LAYOUT_STABLE
            )
    }
}
