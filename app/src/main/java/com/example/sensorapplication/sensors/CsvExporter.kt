package com.example.sensorapplication.sensors

import android.content.Context
import android.content.Intent
import androidx.core.content.FileProvider
import java.io.File

object CsvExporter {

    fun exportRaw(context: Context, samples: List<RawSensorSample>) {
        val header = "timestamp,acc_x,acc_y,acc_z,gyro_x,gyro_y,gyro_z"
        val rows = samples.joinToString("\n") { s ->
            "${s.timestamp},${s.accX},${s.accY},${s.accZ},${s.gyroX},${s.gyroY},${s.gyroZ}"
        }
        share(context, "raw_sensor_data.csv", "$header\n$rows")
    }

    fun exportFeatures(context: Context, windows: List<FeatureWindow>) {
        val header = FeatureExtractor.csvHeader()
        val rows = windows.joinToString("\n") { w ->
            "${w.timestamp},${FeatureExtractor.featuresToCsvRow(w)}"
        }
        share(context, "har_features.csv", "timestamp,$header\n$rows")
    }

    private fun share(context: Context, filename: String, content: String) {
        val file = File(context.getExternalFilesDir(null), filename)
        file.writeText(content)
        val uri = FileProvider.getUriForFile(
            context,
            "${context.packageName}.fileprovider",
            file
        )
        val intent = Intent(Intent.ACTION_SEND).apply {
            type = "text/csv"
            putExtra(Intent.EXTRA_STREAM, uri)
            addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)
        }
        context.startActivity(Intent.createChooser(intent, "CSV exportieren"))
    }
}
