package com.example.sensorapplication.sensors

import kotlin.math.sqrt

object FeatureExtractor {

    const val WINDOW_SIZE = 64
    private val AXES = listOf("acc_x", "acc_y", "acc_z", "gyro_x", "gyro_y", "gyro_z")

    fun csvHeader(): String =
        AXES.flatMap { axis -> listOf("${axis}_mean", "${axis}_std", "${axis}_min", "${axis}_max") }
            .joinToString(",") + ",label"

    fun extract(window: List<RawSensorSample>): FloatArray {
        val axes = listOf(
            window.map { it.accX },
            window.map { it.accY },
            window.map { it.accZ },
            window.map { it.gyroX },
            window.map { it.gyroY },
            window.map { it.gyroZ }
        )
        val result = FloatArray(AXES.size * 4)
        var i = 0
        for (values in axes) {
            val mean = values.sum() / values.size
            val variance = values.sumOf { ((it - mean) * (it - mean)).toDouble() }.toFloat() / values.size
            result[i++] = mean
            result[i++] = sqrt(variance)
            result[i++] = values.min()
            result[i++] = values.max()
        }
        return result
    }

    fun featuresToCsvRow(window: FeatureWindow): String =
        window.features.joinToString(",") + ",${window.label.name}"
}
