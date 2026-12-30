package org.openadsb.feeder

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.ui.unit.dp
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext

class MainActivity : ComponentActivity() {
    private val stationRepository by lazy { StationLocationRepository(applicationContext) }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContent { FeederApp(stationRepository) }
    }

    override fun onDestroy() {
        stationRepository.close()
        super.onDestroy()
    }
}

private val feederPages = listOf("Dashboard", "Live map", "Aircraft", "Setup")

@Composable
private fun FeederApp(stationRepository: StationLocationRepository) {
    var selectedPage by rememberSaveable { mutableIntStateOf(0) }
    var demoRunning by rememberSaveable { mutableStateOf(false) }

    MaterialTheme(
        colorScheme = darkColorScheme(
            primary = Color(0xFF40D9B3),
            secondary = Color(0xFF78B7FF),
            background = Color(0xFF07111B),
            surface = Color(0xFF101D28),
        ),
    ) {
        Scaffold(
            containerColor = MaterialTheme.colorScheme.background,
            bottomBar = {
                NavigationBar(containerColor = MaterialTheme.colorScheme.surface) {
                    feederPages.forEachIndexed { index, label ->
                        NavigationBarItem(
                            selected = selectedPage == index,
                            onClick = { selectedPage = index },
                            icon = { Text(listOf("⌂", "◎", "✈", "⚙")[index]) },
                            label = { Text(label) },
                        )
                    }
                }
            },
        ) { contentPadding ->
            when (selectedPage) {
                0 -> DashboardScreen(
                    demoRunning = demoRunning,
                    onDemoRunningChange = { demoRunning = it },
                    modifier = Modifier.padding(contentPadding),
                )
                1 -> UnavailableScreen(
                    title = "Live map",
                    message = "No receiver or aircraft position source is connected. Map data is not available in this demo.",
                    modifier = Modifier.padding(contentPadding),
                )
                2 -> UnavailableScreen(
                    title = "Aircraft",
                    message = "There are no live aircraft records. The shared core can decode and track DF17, but no receiver source is connected.",
                    modifier = Modifier.padding(contentPadding),
                )
                else -> StationSetupScreen(
                    repository = stationRepository,
                    modifier = Modifier.padding(contentPadding),
                )
            }
        }
    }
}

@Composable
private fun StationSetupScreen(repository: StationLocationRepository, modifier: Modifier = Modifier) {
    val scope = rememberCoroutineScope()
    var savedStation by remember { mutableStateOf<StationConfiguration?>(null) }
    var loaded by remember { mutableStateOf(false) }
    var edited by rememberSaveable { mutableStateOf(false) }
    var stationName by rememberSaveable { mutableStateOf("") }
    var latitude by rememberSaveable { mutableStateOf("") }
    var longitude by rememberSaveable { mutableStateOf("") }
    var altitude by rememberSaveable { mutableStateOf("") }
    var userConfirmed by rememberSaveable { mutableStateOf(false) }
    var saving by remember { mutableStateOf(false) }
    var feedback by remember { mutableStateOf<String?>(null) }
    var feedbackIsError by remember { mutableStateOf(false) }

    LaunchedEffect(repository) {
        val stored = withContext(Dispatchers.IO) { repository.load() }
        savedStation = stored
        if (!edited) {
            stationName = stored?.name.orEmpty()
            latitude = stored?.latitudeDegrees?.toString().orEmpty()
            longitude = stored?.longitudeDegrees?.toString().orEmpty()
            altitude = stored?.altitudeMeters?.toString().orEmpty()
        }
        loaded = true
    }

    Column(
        modifier = modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(horizontal = 20.dp, vertical = 24.dp),
        verticalArrangement = Arrangement.spacedBy(14.dp),
    ) {
        Text("STATION", style = MaterialTheme.typography.labelLarge, color = MaterialTheme.colorScheme.primary)
        Text("Antenna location", style = MaterialTheme.typography.headlineMedium, fontWeight = FontWeight.SemiBold)
        Text(
            "Enter the antenna and receiver location. Phone location is not assumed to be the station location.",
            color = MaterialTheme.colorScheme.onSurfaceVariant,
        )

        if (savedStation != null) {
            Card(colors = CardDefaults.cardColors(containerColor = Color(0xFF17313A))) {
                Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(4.dp)) {
                    Text("SAVED · USER VERIFIED", color = MaterialTheme.colorScheme.primary, fontWeight = FontWeight.Bold)
                    Text(savedStation!!.name, style = MaterialTheme.typography.titleMedium)
                    Text("${savedStation!!.latitudeDegrees}, ${savedStation!!.longitudeDegrees} · ${savedStation!!.source}")
                    savedStation!!.altitudeMeters?.let { Text("Altitude: $it m") }
                }
            }
        } else if (loaded) {
            Text("No station location has been saved.", color = MaterialTheme.colorScheme.onSurfaceVariant)
        }

        OutlinedTextField(
            value = stationName,
            onValueChange = { stationName = it; edited = true; userConfirmed = false },
            label = { Text("Station name") },
            singleLine = true,
            enabled = loaded && !saving,
            modifier = Modifier.fillMaxWidth(),
        )
        OutlinedTextField(
            value = latitude,
            onValueChange = { latitude = it; edited = true; userConfirmed = false },
            label = { Text("Latitude (degrees)") },
            singleLine = true,
            enabled = loaded && !saving,
            keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Decimal),
            modifier = Modifier.fillMaxWidth(),
        )
        OutlinedTextField(
            value = longitude,
            onValueChange = { longitude = it; edited = true; userConfirmed = false },
            label = { Text("Longitude (degrees)") },
            singleLine = true,
            enabled = loaded && !saving,
            keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Decimal),
            modifier = Modifier.fillMaxWidth(),
        )
        OutlinedTextField(
            value = altitude,
            onValueChange = { altitude = it; edited = true; userConfirmed = false },
            label = { Text("Altitude above sea level (metres, optional)") },
            singleLine = true,
            enabled = loaded && !saving,
            keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Decimal),
            modifier = Modifier.fillMaxWidth(),
        )

        Row(verticalAlignment = Alignment.CenterVertically) {
            Checkbox(checked = userConfirmed, onCheckedChange = { userConfirmed = it }, enabled = loaded && !saving)
            Text("I confirmed these coordinates match the antenna location.")
        }
        Button(
            onClick = {
                saving = true
                feedback = null
                scope.launch {
                    val result = withContext(Dispatchers.IO) {
                        repository.saveManual(stationName, latitude, longitude, altitude, userConfirmed)
                    }
                    savedStation = result.station ?: savedStation
                    if (result.station != null) edited = false
                    feedbackIsError = result.errorMessage != null
                    feedback = result.errorMessage ?: "Station location saved on this device."
                    userConfirmed = false
                    saving = false
                }
            },
            enabled = loaded && !saving,
        ) {
            Text(if (saving) "SAVING…" else "SAVE STATION")
        }
        feedback?.let {
            Text(it, color = if (feedbackIsError) MaterialTheme.colorScheme.error else MaterialTheme.colorScheme.primary)
        }
        Text(
            "Source: manual entry. GPS, map selection, cloud sync and terrain-based altitude validation are not available.",
            style = MaterialTheme.typography.bodySmall,
            color = MaterialTheme.colorScheme.onSurfaceVariant,
        )
    }
}

@Composable
private fun DashboardScreen(
    demoRunning: Boolean,
    onDemoRunningChange: (Boolean) -> Unit,
    modifier: Modifier = Modifier,
) {
    Column(
        modifier = modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(horizontal = 20.dp, vertical = 24.dp),
        verticalArrangement = Arrangement.spacedBy(16.dp),
    ) {
        Text("OPENADSB FEEDER", style = MaterialTheme.typography.labelLarge, color = MaterialTheme.colorScheme.primary)
        Text("Receiver dashboard", style = MaterialTheme.typography.headlineMedium, fontWeight = FontWeight.SemiBold)
        Text("Local station overview", color = MaterialTheme.colorScheme.onSurfaceVariant)

        Card(colors = CardDefaults.cardColors(containerColor = Color(0xFF17313A))) {
            Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(6.dp)) {
                Text("DEMO MODE", color = MaterialTheme.colorScheme.primary, fontWeight = FontWeight.Bold)
                Text("No live SDR or aircraft data is being received.")
            }
        }

        Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
            StatusCard(
                title = "Receiver",
                value = if (demoRunning) "Demo running" else "Stopped",
                detail = "Local UI simulation",
                modifier = Modifier.weight(1f),
            )
            StatusCard(
                title = "USB device",
                value = "Unavailable",
                detail = "USB adapter not implemented",
                modifier = Modifier.weight(1f),
            )
        }

        Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
            StatusCard(title = "Aircraft", value = "0 · DEMO", detail = "No decoded messages", modifier = Modifier.weight(1f))
            StatusCard(title = "Messages", value = "0 · DEMO", detail = "No receiver input", modifier = Modifier.weight(1f))
        }

        Card(colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface)) {
            Column(Modifier.padding(16.dp), verticalArrangement = Arrangement.spacedBy(12.dp)) {
                Text("Demo controls", style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.SemiBold)
                Text("These buttons change only the demo status shown above.", color = MaterialTheme.colorScheme.onSurfaceVariant)
                Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
                    Button(onClick = { onDemoRunningChange(true) }, enabled = !demoRunning) {
                        Text("START DEMO")
                    }
                    OutlinedButton(onClick = { onDemoRunningChange(false) }, enabled = demoRunning) {
                        Text("STOP DEMO")
                    }
                }
            }
        }

        Text(
            "The shared C++ core can decode and track selected DF17 messages. Android receiver input, USB reception, receiver-data storage and network outputs are not connected yet.",
            style = MaterialTheme.typography.bodySmall,
            color = MaterialTheme.colorScheme.onSurfaceVariant,
        )
    }
}

@Composable
private fun StatusCard(title: String, value: String, detail: String, modifier: Modifier = Modifier) {
    Card(
        modifier = modifier,
        colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface),
    ) {
        Column(
            modifier = Modifier.fillMaxWidth().padding(14.dp),
            verticalArrangement = Arrangement.spacedBy(6.dp),
        ) {
            Text(title, style = MaterialTheme.typography.labelLarge, color = MaterialTheme.colorScheme.onSurfaceVariant)
            Text(value, style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.SemiBold)
            Text(detail, style = MaterialTheme.typography.bodySmall, color = MaterialTheme.colorScheme.onSurfaceVariant)
        }
    }
}

@Composable
private fun UnavailableScreen(title: String, message: String, modifier: Modifier = Modifier) {
    Column(
        modifier = modifier.fillMaxSize().padding(24.dp),
        verticalArrangement = Arrangement.Center,
        horizontalAlignment = Alignment.Start,
    ) {
        Text("NOT IMPLEMENTED", color = MaterialTheme.colorScheme.primary, style = MaterialTheme.typography.labelLarge)
        Spacer(Modifier.height(8.dp))
        Text(title, style = MaterialTheme.typography.headlineMedium, fontWeight = FontWeight.SemiBold)
        Spacer(Modifier.height(12.dp))
        Text(message, color = MaterialTheme.colorScheme.onSurfaceVariant)
    }
}
