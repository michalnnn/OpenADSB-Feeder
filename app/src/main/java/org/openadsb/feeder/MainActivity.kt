package org.openadsb.feeder

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.compose.foundation.layout.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContent { DemoScreen() }
    }
}

@Composable
private fun DemoScreen() {
    var running by remember { mutableStateOf(false) }
    MaterialTheme {
        Column(Modifier.fillMaxSize().padding(24.dp), verticalArrangement = Arrangement.spacedBy(12.dp)) {
            Text("OpenADSB Feeder", style = MaterialTheme.typography.headlineMedium)
            Text("DEMO — SDR příjem není implementován")
            Text("USB: nepřipojeno / neověřeno")
            Text("Přijímač: ${if (running) "DEMO spuštěno" else "zastaven"}")
            Text("Přijaté rámce: 0 (demo)")
            Text("Aktivní letadla: 0 (demo)")
            Text("Síťový server: vypnut")
            Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
                Button(onClick = { running = true }, enabled = !running) { Text("START") }
                OutlinedButton(onClick = { running = false }, enabled = running) { Text("STOP") }
            }
        }
    }
}
