package com.example.sensorapplication.ui

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ExperimentalLayoutApi
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.Card
import androidx.compose.material3.FilterChip
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import com.example.sensorapplication.sensors.ActivityLabel
import com.example.sensorapplication.sensors.FeatureExtractor
import com.example.sensorapplication.sensors.RecordingMode
import com.example.sensorapplication.sensors.SensorViewModel
import kotlinx.coroutines.delay

@OptIn(ExperimentalLayoutApi::class)
@Composable
fun RecordingScreen(viewModel: SensorViewModel, contentPadding: PaddingValues = PaddingValues()) {
    val isRecording by viewModel.isRecording.collectAsState()
    val currentLabel by viewModel.currentLabel.collectAsState()
    val recordingMode by viewModel.recordingMode.collectAsState()
    val rawCount by viewModel.recordedRawSamples.collectAsState()
    val windows by viewModel.recordedWindows.collectAsState()

    var elapsedSeconds by remember { mutableIntStateOf(0) }
    LaunchedEffect(isRecording) {
        if (isRecording) {
            elapsedSeconds = 0
            while (true) {
                delay(1000)
                elapsedSeconds++
            }
        }
    }

    Column(
        modifier = Modifier
            .fillMaxSize()
            .background(MaterialTheme.colorScheme.background)
            .padding(contentPadding)
            .padding(20.dp),
        verticalArrangement = Arrangement.spacedBy(20.dp)
    ) {
        Text("Datenaufnahme", style = MaterialTheme.typography.headlineMedium)

        Card(shape = RoundedCornerShape(16.dp)) {
            Column(
                modifier = Modifier.padding(16.dp).fillMaxWidth(),
                verticalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                Text("Modus", style = MaterialTheme.typography.labelLarge)
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    RecordingMode.entries.forEach { mode ->
                        FilterChip(
                            selected = recordingMode == mode,
                            onClick = { if (!isRecording) viewModel.setRecordingMode(mode) },
                            label = { Text(mode.displayName) }
                        )
                    }
                }
            }
        }

        Card(shape = RoundedCornerShape(16.dp)) {
            Column(
                modifier = Modifier.padding(16.dp).fillMaxWidth(),
                verticalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                Text("Aktivität", style = MaterialTheme.typography.labelLarge)
                FlowRow(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    ActivityLabel.entries.forEach { label ->
                        FilterChip(
                            selected = currentLabel == label,
                            onClick = { viewModel.setLabel(label) },
                            label = { Text(label.displayName) }
                        )
                    }
                }
            }
        }

        Card(shape = RoundedCornerShape(16.dp)) {
            Column(
                modifier = Modifier.padding(16.dp).fillMaxWidth(),
                horizontalAlignment = Alignment.CenterHorizontally,
                verticalArrangement = Arrangement.spacedBy(12.dp)
            ) {
                if (isRecording) {
                    Text(
                        text = "● AUFNAHME LÄUFT  %02d:%02d".format(elapsedSeconds / 60, elapsedSeconds % 60),
                        style = MaterialTheme.typography.titleMedium,
                        color = MaterialTheme.colorScheme.error
                    )
                    val count = if (recordingMode == RecordingMode.RAW) rawCount.size
                    else windows.size
                    val unit = if (recordingMode == RecordingMode.RAW) "Samples" else "Windows (à ${FeatureExtractor.WINDOW_SIZE} Samples)"
                    Text("$count $unit gespeichert", style = MaterialTheme.typography.bodyMedium)

                    Button(
                        onClick = { viewModel.stopRecording() },
                        colors = ButtonDefaults.buttonColors(containerColor = MaterialTheme.colorScheme.error)
                    ) {
                        Text("STOP")
                    }
                } else {
                    val count = if (recordingMode == RecordingMode.RAW) rawCount.size else windows.size
                    val unit = if (recordingMode == RecordingMode.RAW) "Samples" else "Windows"
                    if (count > 0) {
                        Text("$count $unit aus letzter Aufnahme", style = MaterialTheme.typography.bodyMedium)
                    }
                    Button(onClick = { viewModel.startRecording() }) {
                        Text("AUFNAHME STARTEN")
                    }
                    if (count > 0) {
                        OutlinedButton(onClick = { viewModel.clearRecordings() }) {
                            Text("Aufnahmen löschen")
                        }
                    }
                }
            }
        }
    }
}
