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
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.OutlinedTextFieldDefaults
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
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
 * The only dialog: the address of the PC. The code is optional, because a
 * server on the user's own network hands out the token without one.
 */
@Composable
fun ConnectPanel(
    host: String,
    onHostChange: (String) -> Unit,
    code: String,
    onCodeChange: (String) -> Unit,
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
                "Verbind met DGscope",
                color = ScopeColors.Text,
                fontSize = 16.sp,
                fontWeight = FontWeight.Bold,
            )
            Text(
                "Zet de server aan op de PC: Systeem, dan Server. Vul het adres in. " +
                    "Een koppelcode is alleen nodig als de PC erom vraagt.",
                color = ScopeColors.TextDim,
                fontSize = 11.sp,
            )
            OutlinedTextField(
                value = host,
                onValueChange = onHostChange,
                label = { Text("Adres") },
                placeholder = { Text("192.168.1.142:8731") },
                singleLine = true,
                keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Uri),
                colors = fieldColors(),
                modifier = Modifier.fillMaxWidth(),
            )
            OutlinedTextField(
                value = code,
                onValueChange = { text -> onCodeChange(text.filter { it.isDigit() }.take(6)) },
                label = { Text("Koppelcode (als de PC erom vraagt)") },
                singleLine = true,
                keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.NumberPassword),
                colors = fieldColors(),
                modifier = Modifier.fillMaxWidth(),
            )
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                Button(
                    onClick = onConnect,
                    enabled = host.isNotBlank(),
                    colors = ButtonDefaults.buttonColors(
                        containerColor = ScopeColors.Accent,
                        contentColor = ScopeColors.ActiveText,
                    ),
                ) {
                    Text("Verbinden", fontWeight = FontWeight.Bold)
                }
                TextButton(onClick = onClose) {
                    Text("Sluiten", color = ScopeColors.TextDim)
                }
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
