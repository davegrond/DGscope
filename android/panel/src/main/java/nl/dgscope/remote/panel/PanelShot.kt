package nl.dgscope.remote.panel

import android.app.Activity
import android.content.ContentValues
import android.content.Intent
import android.graphics.Bitmap
import android.net.Uri
import android.os.Build
import android.os.Environment
import android.os.Handler
import android.os.Looper
import android.provider.MediaStore
import android.view.PixelCopy
import androidx.core.content.FileProvider
import java.io.File
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

/**
 * Copies the pixels of the window, so the picture holds exactly what the panel
 * shows, including the tube effect.
 */
fun capturePanel(activity: Activity, onShot: (Bitmap) -> Unit) {
    val view = activity.window.decorView
    if (view.width <= 0 || view.height <= 0) return
    val bitmap = Bitmap.createBitmap(view.width, view.height, Bitmap.Config.ARGB_8888)
    PixelCopy.request(
        activity.window,
        bitmap,
        { result -> if (result == PixelCopy.SUCCESS) onShot(bitmap) },
        Handler(Looper.getMainLooper()),
    )
}

/**
 * Puts the picture in the gallery and opens the share sheet. Android 9 and
 * older have no shared picture store here, so those keep it in the app's own
 * pictures folder and share from there.
 */
fun saveAndSharePanel(activity: Activity, bitmap: Bitmap): Boolean {
    val name = "dgscope-" + SimpleDateFormat("yyyyMMdd-HHmmss", Locale.US).format(Date()) + ".png"
    val uri: Uri? = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
        val values = ContentValues().apply {
            put(MediaStore.Images.Media.DISPLAY_NAME, name)
            put(MediaStore.Images.Media.MIME_TYPE, "image/png")
            put(MediaStore.Images.Media.RELATIVE_PATH, Environment.DIRECTORY_PICTURES + "/DGscope")
            put(MediaStore.Images.Media.IS_PENDING, 1)
        }
        val resolver = activity.contentResolver
        val target = resolver.insert(MediaStore.Images.Media.EXTERNAL_CONTENT_URI, values)
        val written = target != null && runCatching {
            resolver.openOutputStream(target).use { out ->
                if (out == null) error("no stream")
                bitmap.compress(Bitmap.CompressFormat.PNG, 100, out)
            }
        }.isSuccess
        if (written) {
            val done = ContentValues().apply { put(MediaStore.Images.Media.IS_PENDING, 0) }
            resolver.update(target!!, done, null, null)
            target
        } else {
            target?.let { resolver.delete(it, null, null) }
            null
        }
    } else {
        val dir = File(activity.getExternalFilesDir(Environment.DIRECTORY_PICTURES), "DGscope")
        dir.mkdirs()
        val file = File(dir, name)
        val written = runCatching {
            file.outputStream().use { out -> bitmap.compress(Bitmap.CompressFormat.PNG, 100, out) }
        }.isSuccess
        if (written) FileProvider.getUriForFile(activity, activity.packageName + ".files", file) else null
    }
    if (uri == null) return false
    val share = Intent(Intent.ACTION_SEND).apply {
        type = "image/png"
        putExtra(Intent.EXTRA_STREAM, uri)
        addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)
    }
    activity.startActivity(Intent.createChooser(share, "Screenshot"))
    return true
}
