package com.example.sensorapplication.ui

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Button
import androidx.compose.material3.Card
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.unit.dp
import com.example.sensorapplication.sensors.ActivityLabel
import com.example.sensorapplication.sensors.CsvExporter
import com.example.sensorapplication.sensors.SensorViewModel

@Composable
fun DataScreen(viewModel: SensorViewModel, contentPadding: PaddingValues = PaddingValues()) {
    val context = LocalContext.current
    val rawSamples by viewModel.recordedRawSamples.collectAsState()
    val windows by viewModel.recordedWindows.collectAsState()
    val classification by viewModel.classificationResult.collectAsState()

    Column(
        modifier = Modifier
            .fillMaxSize()
            .background(MaterialTheme.colorScheme.background)
            .padding(contentPadding)
            .padding(20.dp),
        verticalArrangement = Arrangement.spacedBy(16.dp)
    ) {
        Text("Daten & Export", style = MaterialTheme.typography.headlineMedium)

        Card(shape = RoundedCornerShape(16.dp)) {
            Column(
                modifier = Modifier.padding(16.dp).fillMaxWidth(),
                verticalArrangement = Arrangement.spacedBy(12.dp)
            ) {
                Text("Live-Klassifikation", style = MaterialTheme.typography.titleMedium)
                Text(
                    text = classification.displayName,
                    style = MaterialTheme.typography.headlineLarge,
                    color = when (classification) {
                        ActivityLabel.UNKNOWN -> MaterialTheme.colorScheme.onSurfaceVariant
                        else -> MaterialTheme.colorScheme.primary
                    }
                )
                Text(
                    text = "Modell: WEKA J48 (acc_y_std, Schwellwert 0.621)",
                    style = MaterialTheme.typography.bodySmall,
                    color = MaterialTheme.colorScheme.onSurfaceVariant
                )
            }
        }

        Card(shape = RoundedCornerShape(16.dp)) {
            Column(
                modifier = Modifier.padding(16.dp).fillMaxWidth(),
                verticalArrangement = Arrangement.spacedBy(12.dp)
            ) {
                Text("Gespeicherte Aufnahmen", style = MaterialTheme.typography.titleMedium)

                ExportRow(
                    label = "Rohdaten (Carrera)",
                    count = rawSamples.size,
                    unit = "Samples",
                    enabled = rawSamples.isNotEmpty(),
                    onExport = { CsvExporter.exportRaw(context, rawSamples) }
                )

                HorizontalDivider()

                ExportRow(
                    label = "HAR-Features",
                    count = windows.size,
                    unit = "Windows",
                    enabled = windows.isNotEmpty(),
                    onExport = { CsvExporter.exportFeatures(context, windows) }
                )
            }
        }

        if (windows.isNotEmpty()) {
            Card(shape = RoundedCornerShape(16.dp)) {
                Column(
                    modifier = Modifier.padding(16.dp).fillMaxWidth(),
                    verticalArrangement = Arrangement.spacedBy(8.dp)
                ) {
                    Text("Label-Verteilung", style = MaterialTheme.typography.titleMedium)
                    val grouped = windows.groupBy { it.label }
                    grouped.entries.sortedBy { it.key.ordinal }.forEach { (label, ws) ->
                        Row(
                            modifier = Modifier.fillMaxWidth(),
                            horizontalArrangement = Arrangement.SpaceBetween
                        ) {
                            Text(label.displayName, style = MaterialTheme.typography.bodyMedium)
                            Text("${ws.size} Windows", style = MaterialTheme.typography.bodyMedium,
                                color = MaterialTheme.colorScheme.primary)
                        }
                    }
                }
            }
        }
    }
}

@Composable
private fun ExportRow(
    label: String,
    count: Int,
    unit: String,
    enabled: Boolean,
    onExport: () -> Unit
) {
    Row(
        modifier = Modifier.fillMaxWidth(),
        horizontalArrangement = Arrangement.SpaceBetween,
        verticalAlignment = Alignment.CenterVertically
    ) {
        Column {
            Text(label, style = MaterialTheme.typography.bodyMedium)
            Text(
                text = if (enabled) "$count $unit" else "Keine Daten",
                style = MaterialTheme.typography.bodySmall,
                color = MaterialTheme.colorScheme.onSurfaceVariant
            )
        }
        Button(onClick = onExport, enabled = enabled) {
            Text("Export CSV")
        }
    }
}
