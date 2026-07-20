package com.example.sensorapplication.ui

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.Card
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.example.sensorapplication.sensors.SensorViewModel
import java.util.Locale

@Composable
fun CyclingScreen(
    viewModel: SensorViewModel,
    contentPadding: PaddingValues = PaddingValues()
) {
    val isCycling by viewModel.isCycling.collectAsState()
    val elapsedSeconds by viewModel.cyclingElapsedSeconds.collectAsState()
    val classification by viewModel.classificationResult.collectAsState()
    val gpsSpeed by viewModel.gpsSpeed.collectAsState()
    val locationName by viewModel.locationName.collectAsState()
    val gpsLocation by viewModel.gpsLocation.collectAsState()

    val activeColor = Color(0xFF4CAF50)
    val inactiveColor = MaterialTheme.colorScheme.onSurfaceVariant

    val hours = elapsedSeconds / 3600
    val minutes = (elapsedSeconds % 3600) / 60
    val seconds = elapsedSeconds % 60
    val timeText = String.format(Locale.getDefault(), "%02d:%02d:%02d", hours, minutes, seconds)

    Column(
        modifier = Modifier
            .fillMaxSize()
            .background(MaterialTheme.colorScheme.background)
            .padding(contentPadding)
            .padding(24.dp),
        horizontalAlignment = Alignment.CenterHorizontally,
        verticalArrangement = Arrangement.spacedBy(24.dp, Alignment.CenterVertically)
    ) {
        Text(
            text = "Fahrrad-Timer",
            style = MaterialTheme.typography.headlineMedium,
            color = MaterialTheme.colorScheme.onBackground
        )

        Box(
            contentAlignment = Alignment.Center,
            modifier = Modifier
                .size(220.dp)
                .background(
                    color = if (isCycling) activeColor.copy(alpha = 0.15f) else inactiveColor.copy(alpha = 0.08f),
                    shape = CircleShape
                )
        ) {
            Column(horizontalAlignment = Alignment.CenterHorizontally) {
                Text(
                    text = timeText,
                    fontSize = 48.sp,
                    color = if (isCycling) activeColor else inactiveColor,
                    textAlign = TextAlign.Center
                )
                Spacer(modifier = Modifier.height(4.dp))
                Text(
                    text = if (isCycling) "aktiv" else "pausiert",
                    style = MaterialTheme.typography.labelLarge,
                    color = if (isCycling) activeColor else inactiveColor
                )
            }
        }

        Text(
            text = "Erkannte Aktivität: ${classification.displayName}",
            style = MaterialTheme.typography.bodyMedium,
            color = MaterialTheme.colorScheme.onSurfaceVariant,
            textAlign = TextAlign.Center
        )

        GpsInfoCard(
            speedKmh = gpsSpeed * 3.6f,
            locationName = locationName,
            accuracyM = gpsLocation?.accuracy,
            modifier = Modifier.fillMaxWidth()
        )

        Text(
            text = if (isCycling)
                "Timer läuft — wird automatisch gestoppt sobald eine andere Aktivität erkannt wird."
            else
                "Timer startet automatisch wenn Radfahren erkannt wird.",
            style = MaterialTheme.typography.bodySmall,
            color = MaterialTheme.colorScheme.onSurfaceVariant,
            textAlign = TextAlign.Center,
            modifier = Modifier.fillMaxWidth()
        )

        Button(
            onClick = { viewModel.resetCyclingTimer() },
            colors = ButtonDefaults.buttonColors(containerColor = MaterialTheme.colorScheme.errorContainer),
        ) {
            Text(
                text = "Timer zurücksetzen",
                color = MaterialTheme.colorScheme.onErrorContainer
            )
        }
    }
}

@Composable
internal fun GpsInfoCard(
    speedKmh: Float,
    locationName: String,
    accuracyM: Float?,
    modifier: Modifier = Modifier
) {
    val gpsColor = Color(0xFF03A9F4)
    Card(
        modifier = modifier.border(1.dp, gpsColor.copy(alpha = 0.4f), RoundedCornerShape(16.dp)),
        shape = RoundedCornerShape(16.dp)
    ) {
        Column(
            modifier = Modifier
                .padding(horizontal = 16.dp, vertical = 12.dp)
                .fillMaxWidth(),
            verticalArrangement = Arrangement.spacedBy(6.dp)
        ) {
            Text(
                text = "GPS",
                style = MaterialTheme.typography.labelLarge,
                color = gpsColor
            )
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceBetween
            ) {
                Column {
                    Text(
                        text = String.format(Locale.getDefault(), "%.1f km/h", speedKmh),
                        style = MaterialTheme.typography.headlineSmall,
                        color = gpsColor
                    )
                    Text(
                        text = "Geschwindigkeit",
                        style = MaterialTheme.typography.bodySmall,
                        color = MaterialTheme.colorScheme.onSurfaceVariant
                    )
                }
                Column(horizontalAlignment = Alignment.End) {
                    Text(
                        text = if (accuracyM != null)
                            String.format(Locale.getDefault(), "±%.0f m", accuracyM)
                        else "—",
                        style = MaterialTheme.typography.bodyMedium,
                        color = MaterialTheme.colorScheme.onSurfaceVariant
                    )
                    Text(
                        text = "Genauigkeit",
                        style = MaterialTheme.typography.bodySmall,
                        color = MaterialTheme.colorScheme.onSurfaceVariant
                    )
                }
            }
            Text(
                text = locationName,
                style = MaterialTheme.typography.bodyMedium,
                color = MaterialTheme.colorScheme.onSurface
            )
        }
    }
}
