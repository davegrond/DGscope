package nl.dgscope.remote

import android.Manifest
import android.content.pm.PackageManager
import android.os.Handler
import android.os.Looper
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.camera.core.ImageAnalysis
import androidx.camera.core.ImageProxy
import androidx.camera.core.Preview
import androidx.camera.lifecycle.ProcessCameraProvider
import androidx.camera.view.PreviewView
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberUpdatedState
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.compose.ui.viewinterop.AndroidView
import androidx.core.content.ContextCompat
import androidx.lifecycle.LifecycleOwner
import com.google.zxing.BarcodeFormat
import com.google.zxing.BinaryBitmap
import com.google.zxing.DecodeHintType
import com.google.zxing.MultiFormatReader
import com.google.zxing.NotFoundException
import com.google.zxing.PlanarYUVLuminanceSource
import com.google.zxing.common.HybridBinarizer
import java.util.concurrent.Executors

/**
 * The camera scanner. It reads the QR code that the server page of the PC
 * shows and closes as soon as the code is good. A code that is not a DGscope
 * code gets one line of text and the camera keeps looking.
 */
@Composable
fun ScanPanel(onCode: (String) -> Unit, onClose: () -> Unit) {
    val context = LocalContext.current
    val owner = context as? LifecycleOwner
    var message by remember { mutableStateOf<String?>(null) }
    var granted by remember {
        mutableStateOf(
            ContextCompat.checkSelfPermission(context, Manifest.permission.CAMERA) ==
                PackageManager.PERMISSION_GRANTED,
        )
    }
    val ask = rememberLauncherForActivityResult(ActivityResultContracts.RequestPermission()) {
        granted = it
        if (!it) message = "The camera is off. Allow the camera to scan the code."
    }
    val executor = remember { Executors.newSingleThreadExecutor() }
    var provider by remember { mutableStateOf<ProcessCameraProvider?>(null) }

    LaunchedEffect(Unit) {
        if (!granted) ask.launch(Manifest.permission.CAMERA)
    }

    // Closing the panel closes the camera too. This runs when the phone turns
    // the screen, when the user taps Close and after a good code.
    DisposableEffect(Unit) {
        onDispose {
            provider?.unbindAll()
            executor.shutdown()
        }
    }

    Box(Modifier.fillMaxSize().background(Color.Black)) {
        if (granted && owner != null) {
            val main = remember { Handler(Looper.getMainLooper()) }
            val deliver by rememberUpdatedState(onCode)
            // The analyzer thread only parses; the screen is touched on main.
            val analyzer = remember {
                QrAnalyzer { text ->
                    val host = QrPayload.host(text)
                    main.post {
                        if (host == null) message = "This is not a DGscope code."
                        else deliver(host)
                    }
                    host != null
                }
            }
            AndroidView(
                modifier = Modifier.fillMaxSize(),
                factory = { viewContext ->
                    PreviewView(viewContext).also { view ->
                        val future = ProcessCameraProvider.getInstance(viewContext)
                        future.addListener({
                            val camera = runCatching { future.get() }.getOrNull()
                            if (camera == null) {
                                message = "No camera on this device."
                                return@addListener
                            }
                            provider = camera
                            val preview = Preview.Builder().build().apply {
                                surfaceProvider = view.surfaceProvider
                            }
                            val analysis = ImageAnalysis.Builder()
                                .setBackpressureStrategy(ImageAnalysis.STRATEGY_KEEP_ONLY_LATEST)
                                .build()
                            analysis.setAnalyzer(executor, analyzer)
                            val bound = runCatching {
                                camera.unbindAll()
                                camera.bindToLifecycle(
                                    owner,
                                    androidx.camera.core.CameraSelector.DEFAULT_BACK_CAMERA,
                                    preview,
                                    analysis,
                                )
                            }
                            if (bound.isFailure)
                                message = "No camera on this device."
                        }, ContextCompat.getMainExecutor(viewContext))
                    }
                },
            )
        }

        Column(
            Modifier
                .align(Alignment.TopStart)
                .padding(12.dp)
                .clip(RoundedCornerShape(6.dp))
                .background(Color(0xCC0E1216))
                .padding(horizontal = 12.dp, vertical = 8.dp),
            verticalArrangement = Arrangement.spacedBy(4.dp),
        ) {
            Text(
                panelText("Scan the code on the PC"),
                color = ScopeColors.Text,
                fontSize = 14.sp,
                fontWeight = FontWeight.Bold,
            )
            Text(
                panelText("System, then Server, on the PC. The app connects at once."),
                color = ScopeColors.TextDim,
                fontSize = 11.sp,
            )
        }

        if (!granted || owner == null) {
            Column(
                Modifier.align(Alignment.Center).padding(16.dp),
                horizontalAlignment = Alignment.CenterHorizontally,
                verticalArrangement = Arrangement.spacedBy(10.dp),
            ) {
                Text(
                    panelText(message ?: if (granted) "No camera on this device."
                    else "Allow the camera to scan the code."),
                    color = ScopeColors.TextDim,
                    fontSize = 12.sp,
                )
                ScopeKey(
                    "Allow camera",
                    onClick = { ask.launch(Manifest.permission.CAMERA) },
                    height = 40.dp,
                    modifier = Modifier.width(180.dp),
                )
            }
        } else {
            // The frame shows where to hold the code; the camera reads the
            // whole picture, so a code outside the frame works too.
            Box(
                Modifier
                    .align(Alignment.Center)
                    .width(300.dp)
                    .height(300.dp)
                    .border(2.dp, ScopeColors.Accent, RoundedCornerShape(8.dp)),
            )
        }

        Row(
            Modifier.align(Alignment.BottomCenter).fillMaxWidth().padding(12.dp),
            horizontalArrangement = Arrangement.spacedBy(10.dp),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            message?.let { text ->
                Text(
                    panelText(text),
                    color = ScopeColors.Text,
                    fontSize = 12.sp,
                    modifier = Modifier
                        .clip(RoundedCornerShape(6.dp))
                        .background(ScopeColors.Warning)
                        .padding(horizontal = 12.dp, vertical = 6.dp),
                )
            }
            Box(Modifier.weight(1f))
            ScopeKey(
                "Close",
                onClick = onClose,
                height = 40.dp,
                modifier = Modifier.width(108.dp),
            )
        }
    }
}

/**
 * Turns the black-and-white camera plane into text. The Y plane alone is a
 * grey picture, which is what a barcode reader wants; no colour conversion is
 * needed. A frame that reads nothing is normal, so it is skipped.
 *
 * The return value of [onText] says whether the scan is over.
 */
private class QrAnalyzer(private val onText: (String) -> Boolean) : ImageAnalysis.Analyzer {
    @Volatile
    private var done = false

    private val reader = MultiFormatReader().apply {
        setHints(
            mapOf(
                DecodeHintType.POSSIBLE_FORMATS to listOf(BarcodeFormat.QR_CODE),
                DecodeHintType.TRY_HARDER to true,
            ),
        )
    }

    override fun analyze(image: ImageProxy) {
        if (done) {
            image.close()
            return
        }
        try {
            val text = read(image)
            if (text != null && onText(text))
                done = true
        } catch (t: Throwable) {
            // Keep the next frame coming; a bad frame is not an error.
        } finally {
            image.close()
        }
    }

    private fun read(image: ImageProxy): String? {
        val plane = image.planes.firstOrNull() ?: return null
        val width = image.width
        val height = image.height
        if (width <= 0 || height <= 0)
            return null
        val grey = grey(plane.buffer, plane.rowStride, width, height)
        return decode(grey, width, height) ?: decode(turned(grey, width, height), height, width)
    }

    /** Copies the Y plane into one row after the other, without the padding. */
    private fun grey(buffer: java.nio.ByteBuffer, rowStride: Int, width: Int, height: Int): ByteArray {
        val out = ByteArray(width * height)
        if (rowStride == width) {
            buffer.rewind()
            buffer.get(out, 0, minOf(buffer.remaining(), out.size))
            return out
        }
        buffer.rewind()
        val row = ByteArray(rowStride)
        var offset = 0
        for (y in 0 until height) {
            val length = minOf(rowStride, buffer.remaining())
            if (length <= 0)
                break
            buffer.get(row, 0, length)
            System.arraycopy(row, 0, out, offset, minOf(width, length))
            offset += width
        }
        return out
    }

    private fun decode(grey: ByteArray, width: Int, height: Int): String? {
        if (width <= 0 || height <= 0)
            return null
        val source = PlanarYUVLuminanceSource(grey, width, height, 0, 0, width, height, false)
        val bitmap = BinaryBitmap(HybridBinarizer(source))
        return try {
            reader.decodeWithState(bitmap).text
        } catch (e: NotFoundException) {
            null
        } finally {
            reader.reset()
        }
    }

    /** The same picture turned a quarter, for a phone held the other way. */
    private fun turned(grey: ByteArray, width: Int, height: Int): ByteArray {
        val out = ByteArray(grey.size)
        for (y in 0 until height) {
            for (x in 0 until width) {
                out[x * height + (height - 1 - y)] = grey[y * width + x]
            }
        }
        return out
    }
}
