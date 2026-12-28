package nl.dgscope.remote

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.OutlinedTextFieldDefaults
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp

/**
 * The only dialog: the address of the PC. The server has no password, so the
 * address is all it needs. Scan QR reads the code on the PC server page and
 * fills the address itself.
 */
@Composable
fun ConnectPanel(
    host: String,
    onHostChange: (String) -> Unit,
    onScan: () -> Unit,
    onConnect: () -> Unit,
    onClose: () -> Unit,
) {
    Box(
        Modifier.fillMaxSize().background(Color(0xCC000000)),
        contentAlignment = Alignment.Center,
    ) {
        Column(
            Modifier
                .width(520.dp)
                .clip(RoundedCornerShape(8.dp))
                .background(ScopeColors.Panel)
                .border(1.dp, ScopeColors.PanelEdge, RoundedCornerShape(8.dp))
                .padding(16.dp),
            verticalArrangement = Arrangement.spacedBy(10.dp),
        ) {
            Text(
                panelText("Connect to DGscope"),
                color = ScopeColors.Text,
                fontSize = 16.sp,
                fontWeight = FontWeight.Bold,
            )
            Text(
                panelText("Turn on the server on the PC: System, then Server. Scan the code on " +
                    "that page, or type the address of the PC."),
                color = ScopeColors.TextDim,
                fontSize = 11.sp,
            )
            ScopeKey(
                "Scan QR",
                onClick = onScan,
                active = true,
                activeColor = ScopeColors.Accent,
                activeText = ScopeColors.ActiveText,
                activeEdge = ScopeColors.Accent,
                height = 40.dp,
                modifier = Modifier.fillMaxWidth(),
            )
            OutlinedTextField(
                value = host,
                onValueChange = onHostChange,
                label = { Text(panelText("Address")) },
                placeholder = { Text("192.168.1.142:8731") },
                singleLine = true,
                keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Uri),
                colors = fieldColors(),
                modifier = Modifier.fillMaxWidth(),
            )
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                ScopeKey(
                    "Connect",
                    onClick = onConnect,
                    enabled = host.isNotBlank(),
                    active = host.isNotBlank(),
                    activeColor = ScopeColors.Accent,
                    activeText = ScopeColors.ActiveText,
                    activeEdge = ScopeColors.Accent,
                    height = 40.dp,
                    modifier = Modifier.weight(1f),
                )
                ScopeKey(
                    "Close",
                    onClick = onClose,
                    height = 40.dp,
                    modifier = Modifier.width(108.dp),
                )
            }
        }
    }
}

@Composable
private fun fieldColors() = OutlinedTextFieldDefaults.colors(
    focusedTextColor = ScopeColors.Text,
    unfocusedTextColor = ScopeColors.Text,
    cursorColor = ScopeColors.Accent,
    focusedBorderColor = ScopeColors.Accent,
    unfocusedBorderColor = ScopeColors.PanelEdge,
    focusedLabelColor = ScopeColors.Accent,
    unfocusedLabelColor = ScopeColors.TextDim,
    focusedPlaceholderColor = ScopeColors.TextDim,
    unfocusedPlaceholderColor = ScopeColors.TextDim,
)
