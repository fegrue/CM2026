package com.example.sensorapplication.ui

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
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
fun RunningScreen(
    viewModel: SensorViewModel,
    contentPadding: PaddingValues = PaddingValues()
) {
    val isRunning by viewModel.isRunning.collectAsState()
    val elapsedSeconds by viewModel.runningElapsedSeconds.collectAsState()
    val classification by viewModel.classificationResult.collectAsState()
    val gpsSpeed by viewModel.gpsSpeed.collectAsState()
    val locationName by viewModel.locationName.collectAsState()
    val gpsLocation by viewModel.gpsLocation.collectAsState()

    val activeColor = Color(0xFF2196F3)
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
            text = "Lauf-Timer",
            style = MaterialTheme.typography.headlineMedium,
            color = MaterialTheme.colorScheme.onBackground
        )

        Box(
            contentAlignment = Alignment.Center,
            modifier = Modifier
                .size(220.dp)
                .background(
                    color = if (isRunning) activeColor.copy(alpha = 0.15f) else inactiveColor.copy(alpha = 0.08f),
                    shape = CircleShape
                )
        ) {
            Column(horizontalAlignment = Alignment.CenterHorizontally) {
                Text(
                    text = timeText,
                    fontSize = 48.sp,
                    color = if (isRunning) activeColor else inactiveColor,
                    textAlign = TextAlign.Center
                )
                Spacer(modifier = Modifier.height(4.dp))
                Text(
                    text = if (isRunning) "aktiv" else "pausiert",
                    style = MaterialTheme.typography.labelLarge,
                    color = if (isRunning) activeColor else inactiveColor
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
            text = if (isRunning)
                "Timer läuft — wird automatisch gestoppt sobald eine andere Aktivität erkannt wird."
            else
                "Timer startet automatisch wenn Laufen erkannt wird.",
            style = MaterialTheme.typography.bodySmall,
            color = MaterialTheme.colorScheme.onSurfaceVariant,
            textAlign = TextAlign.Center,
            modifier = Modifier.fillMaxWidth()
        )

        Button(
            onClick = { viewModel.resetRunningTimer() },
            colors = ButtonDefaults.buttonColors(containerColor = MaterialTheme.colorScheme.errorContainer),
        ) {
            Text(
                text = "Timer zurücksetzen",
                color = MaterialTheme.colorScheme.onErrorContainer
            )
        }
    }
}
