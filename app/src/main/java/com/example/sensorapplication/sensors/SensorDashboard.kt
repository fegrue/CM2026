package com.example.sensorapplication.sensors

import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Card
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.StrokeJoin
import androidx.compose.ui.graphics.drawscope.DrawScope
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.lifecycle.viewmodel.compose.viewModel
import com.example.sensorapplication.ui.GpsInfoCard
import java.time.Instant
import java.time.ZoneId
import java.time.format.DateTimeFormatter
import java.util.Locale

@Composable
fun SensorDashboard(
    viewModel: SensorViewModel = viewModel(),
    contentPadding: PaddingValues = PaddingValues()
) {
    val samples by viewModel.samples.collectAsState()
    val latest by viewModel.latestSample.collectAsState()
    val gpsSpeed by viewModel.gpsSpeed.collectAsState()
    val locationName by viewModel.locationName.collectAsState()
    val gpsLocation by viewModel.gpsLocation.collectAsState()

    Column(
        modifier = Modifier
            .fillMaxSize()
            .background(MaterialTheme.colorScheme.background)
            .padding(contentPadding)
            .padding(20.dp),
        verticalArrangement = Arrangement.spacedBy(16.dp)
    ) {
        Text(
            text = "Inertial Monitoring",
            style = MaterialTheme.typography.headlineMedium,
            color = MaterialTheme.colorScheme.onBackground
        )

        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            MetricCard(
                label = "Accelerometer",
                value = latest?.accelerometer,
                accent = MaterialTheme.colorScheme.primary,
                modifier = Modifier.weight(1f)
            )
            MetricCard(
                label = "Gyroscope",
                value = latest?.gyroscope,
                accent = MaterialTheme.colorScheme.secondary,
                modifier = Modifier.weight(1f)
            )
        }

        Card(
            modifier = Modifier
                .fillMaxWidth()
                .height(280.dp),
            shape = RoundedCornerShape(24.dp)
        ) {
            Column(modifier = Modifier.fillMaxSize()) {
                SensorChart(
                    samples = samples,
                    modifier = Modifier
                        .fillMaxWidth()
                        .weight(1f)
                        .padding(16.dp)
                )
                Text(
                    text = "Live-Liniendiagramm",
                    modifier = Modifier
                        .padding(start = 16.dp, bottom = 8.dp),
                    style = MaterialTheme.typography.bodyMedium
                )
            }
        }

        GpsInfoCard(
            speedKmh = gpsSpeed * 3.6f,
            locationName = locationName,
            accuracyM = gpsLocation?.accuracy,
            modifier = Modifier.fillMaxWidth()
        )

        Text(
            text = "Letzte Einträge",
            style = MaterialTheme.typography.titleMedium,
            color = Color.White
        )
        HistoryList(samples = samples)
    }
}

@Composable
private fun MetricCard(label: String, value: Float?, accent: Color, modifier: Modifier = Modifier) {
    Card(
        modifier = modifier
            .border(1.dp, accent.copy(alpha = 0.4f), RoundedCornerShape(16.dp)),
        shape = RoundedCornerShape(16.dp)
    ) {
        Column(
            modifier = Modifier
                .padding(12.dp)
                .fillMaxWidth(),
            verticalArrangement = Arrangement.spacedBy(4.dp)
        ) {
            Text(label, style = MaterialTheme.typography.labelLarge)
            Text(
                text = value?.format(1) ?: "—",
                style = MaterialTheme.typography.headlineSmall,
                color = accent
            )
            Text(
                text = "m/s²",
                style = MaterialTheme.typography.bodySmall,
                color = MaterialTheme.colorScheme.onSurfaceVariant
            )
        }
    }
}

@Composable
private fun SensorChart(samples: List<SensorSample>, modifier: Modifier = Modifier) {
    if (samples.isEmpty()) {
        Box(
            modifier = modifier,
            contentAlignment = Alignment.Center
        ) {
            Text(
                text = "Warte auf Sensorwerte…",
                style = MaterialTheme.typography.bodyMedium,
                color = MaterialTheme.colorScheme.onSurfaceVariant
            )
        }
        return
    }

    val primaryColor = MaterialTheme.colorScheme.primary
    val secondaryColor = MaterialTheme.colorScheme.secondary
    val gridColor = MaterialTheme.colorScheme.onSurfaceVariant.copy(alpha = 0.2f)

    Box(modifier = modifier) {
        Canvas(modifier = Modifier.fillMaxSize()) {
            val canvasWidth = size.width
            val canvasHeight = size.height
            drawGrid(lines = 4, height = canvasHeight, width = canvasWidth, color = gridColor)
            val maxMagnitude = samples.maxOf { it.maxMagnitude }.coerceAtLeast(1f)
            val xStep = if (samples.size > 1) canvasWidth / (samples.size - 1) else canvasWidth

            fun buildPath(valueSelector: (SensorSample) -> Float): Path {
                val path = Path()
                samples.forEachIndexed { index, sample ->
                    val normalized = (valueSelector(sample) / maxMagnitude).coerceIn(0f, 1f)
                    val x = index * xStep
                    val y = canvasHeight - normalized * canvasHeight
                    if (index == 0) {
                        path.moveTo(x, y)
                    } else {
                        path.lineTo(x, y)
                    }
                }
                return path
            }

            val stroke = Stroke(width = 3.dp.toPx(), cap = StrokeCap.Round, join = StrokeJoin.Round)
            drawPath(
                path = buildPath { it.accelerometer },
                color = primaryColor,
                style = stroke
            )
            drawPath(
                path = buildPath { it.gyroscope },
                color = secondaryColor,
                style = stroke
            )
        }
        LegendRow(primaryColor = primaryColor, secondaryColor = secondaryColor)
    }
}

private fun DrawScope.drawGrid(lines: Int, height: Float, width: Float, color: Color) {
    for (line in 0..lines) {
        val y = height / lines * line
        drawLine(
            color = color,
            start = Offset(0f, y),
            end = Offset(width, y),
            strokeWidth = 1.dp.toPx()
        )
    }
}

@Composable
private fun LegendRow(primaryColor: Color, secondaryColor: Color) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .padding(top = 8.dp),
        horizontalArrangement = Arrangement.spacedBy(12.dp)
    ) {
        LegendDot(color = primaryColor, label = "Beschleunigung")
        LegendDot(color = secondaryColor, label = "Gyro")
    }
}

@Composable
private fun LegendDot(color: Color, label: String) {
    Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(6.dp)) {
        Box(
            modifier = Modifier
                .size(12.dp)
                .background(color, shape = RoundedCornerShape(6.dp))
        )
        Text(
            text = label,
            style = MaterialTheme.typography.bodySmall,
            color = MaterialTheme.colorScheme.onSurfaceVariant
        )
    }
}

@Composable
private fun HistoryList(samples: List<SensorSample>) {
    val previewSamples = samples.secondSpacedPreview(count = 4, stepMillis = 1_000L)
    if (previewSamples.isEmpty()) {
        Text(
            text = "Noch keine Historie verfügbar",
            style = MaterialTheme.typography.bodyMedium,
            color = MaterialTheme.colorScheme.onSurfaceVariant
        )
        return
    }

    LazyColumn(verticalArrangement = Arrangement.spacedBy(8.dp)) {
        items(previewSamples) { sample ->
            HistoryRow(sample = sample)
        }
    }
}

private fun List<SensorSample>.secondSpacedPreview(count: Int, stepMillis: Long): List<SensorSample> {
    if (isEmpty()) return emptyList()

    val latestTimestamp = last().timestamp
    val result = ArrayList<SensorSample>(count)
    val usedTimestamps = HashSet<Long>(count)

    for (offset in 0 until count) {
        val targetTimestamp = latestTimestamp - offset * stepMillis
        val candidate = lastOrNull { it.timestamp <= targetTimestamp } ?: continue
        if (usedTimestamps.add(candidate.timestamp)) {
            result.add(candidate)
        }
    }

    return result
}

@Composable
private fun HistoryRow(sample: SensorSample) {
    val formattedTime = timeFormatter.format(Instant.ofEpochMilli(sample.timestamp))
    Card(
        modifier = Modifier
            .fillMaxWidth(),
        shape = RoundedCornerShape(16.dp)
    ) {
        Row(
            modifier = Modifier
                .padding(12.dp)
                .fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceBetween,
            verticalAlignment = Alignment.CenterVertically
        ) {
            Column(modifier = Modifier.weight(1f)) {
                Text(formattedTime, style = MaterialTheme.typography.bodySmall)
                Text(
                    text = "Acc ${sample.accelerometer.format(1)} m/s²",
                    style = MaterialTheme.typography.labelLarge,
                    maxLines = 1,
                    overflow = TextOverflow.Ellipsis
                )
            }
            Text(
                text = "Gyro ${sample.gyroscope.format(1)} m/s²",
                style = MaterialTheme.typography.labelLarge
            )
        }
    }
}

private val timeFormatter: DateTimeFormatter = DateTimeFormatter
    .ofPattern("HH:mm:ss")
    .withZone(ZoneId.systemDefault())

private fun Float.format(decimals: Int): String =
    String.format(Locale.getDefault(), "%.${decimals}f", this)

