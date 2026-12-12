package nl.dgscope.remote.panel

import android.content.pm.ActivityInfo
import android.os.Bundle
import android.view.View
import android.view.WindowManager
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.compose.ui.graphics.Color
import nl.dgscope.remote.DgscopeTheme
import nl.dgscope.remote.ScopeColors

/**
 * The phone as the front panel of the meter: portrait, no system bars, and
 * the screen stays on. Both the start and the close play the tube.
 */
class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        requestedOrientation = ActivityInfo.SCREEN_ORIENTATION_SENSOR_PORTRAIT
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        hideSystemBars()
        // The chosen colours come back before the first frame is drawn.
        val prefs = getSharedPreferences("dgscope", MODE_PRIVATE)
        ScopeColors.select(prefs.getInt("theme", 0))
        ScopeColors.setGrid(prefs.getInt("grid", nl.dgscope.remote.GridLevelDefault))
        ScopeColors.setAxis(prefs.getInt("axis", nl.dgscope.remote.GridLevelDefault))
        ScopeColors.setChannel1(storedColour(prefs.getInt("channel1Color", 0)))
        ScopeColors.setChannel2(storedColour(prefs.getInt("channel2Color", 0)))
        setContent {
            DgscopeTheme {
                PanelApp()
            }
        }
    }

    override fun onWindowFocusChanged(hasFocus: Boolean) {
        super.onWindowFocusChanged(hasFocus)
        if (hasFocus) hideSystemBars()
    }

    /** A stored ARGB colour, or null for the colour of the theme. */
    private fun storedColour(argb: Int): Color? = if (argb == 0) null else Color(argb)

    private fun hideSystemBars() {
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
