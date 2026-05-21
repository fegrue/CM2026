package com.example.sensorapplication.sensors

import android.app.Application
import android.hardware.Sensor
import android.hardware.SensorEvent
import android.hardware.SensorEventListener
import android.hardware.SensorManager
import android.os.SystemClock
import androidx.lifecycle.AndroidViewModel
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlin.math.sqrt

data class SensorSample(
    val timestamp: Long,
    val accelerometer: Float,
    val gyroscope: Float
) {
    val maxMagnitude: Float = maxOf(accelerometer, gyroscope)
}

class SensorViewModel(application: Application) : AndroidViewModel(application), SensorEventListener {
    private val sensorManager = application.getSystemService(SensorManager::class.java)
    private val accelerometerSensor = sensorManager?.getDefaultSensor(Sensor.TYPE_ACCELEROMETER)
    private val gyroscopeSensor = sensorManager?.getDefaultSensor(Sensor.TYPE_GYROSCOPE)

    private val _samples = MutableStateFlow<List<SensorSample>>(emptyList())
    val samples: StateFlow<List<SensorSample>> = _samples.asStateFlow()

    private val _latestSample = MutableStateFlow<SensorSample?>(null)
    val latestSample: StateFlow<SensorSample?> = _latestSample.asStateFlow()

    private val history = ArrayDeque<SensorSample>(HISTORY_LIMIT)

    private val _isCollecting = MutableStateFlow(true)
    val isCollecting: StateFlow<Boolean> = _isCollecting.asStateFlow()

    private var lastAcceleration = 0f
    private var lastGyroscope = 0f
    private var hasAcceleration = false
    private var hasGyroscope = false
    private var accelerationUpdated = false
    private var gyroscopeUpdated = false
    private var lastEmissionNanos = 0L

    companion object {
        private const val HISTORY_LIMIT = 180
        private const val SAMPLE_INTERVAL_NANOS = 50_000_000L
    }

    init {
        registerSensors()
    }

    private fun registerSensors() {
        if (!_isCollecting.value) return
        sensorManager ?: return
        accelerometerSensor?.also {
            sensorManager.registerListener(this, it, SensorManager.SENSOR_DELAY_GAME)
        }
        gyroscopeSensor?.also {
            sensorManager.registerListener(this, it, SensorManager.SENSOR_DELAY_GAME)
        }
    }
    fun startCollection() {
        if (_isCollecting.value) return

        _isCollecting.value = true
        registerSensors()
    }

    fun stopCollection() {
        if (!_isCollecting.value) return

        _isCollecting.value = false
        sensorManager?.unregisterListener(this)
    }

    private fun pushSample() {
        val sample = SensorSample(
            timestamp = System.currentTimeMillis(),
            accelerometer = lastAcceleration,
            gyroscope = lastGyroscope
        )
        if (history.size >= HISTORY_LIMIT) {
            history.removeFirst()
        }
        history.addLast(sample)
        _samples.value = history.toList()
        _latestSample.value = sample
    }

    private fun maybePushSample(nowNanos: Long) {
        if (!hasAcceleration || !hasGyroscope) return
        if (!accelerationUpdated || !gyroscopeUpdated) return
        if (nowNanos - lastEmissionNanos < SAMPLE_INTERVAL_NANOS) return
        lastEmissionNanos = nowNanos
        pushSample()
        accelerationUpdated = false
        gyroscopeUpdated = false
    }

    private fun computeMagnitude(values: FloatArray): Float {
        var sum = 0f
        for (value in values) {
            sum += value * value
        }
        return sqrt(sum)
    }

    override fun onSensorChanged(event: SensorEvent) {
        if (!_isCollecting.value) return
        val nowNanos = SystemClock.elapsedRealtimeNanos()
        when (event.sensor.type) {
            Sensor.TYPE_ACCELEROMETER -> {
                lastAcceleration = computeMagnitude(event.values)
                hasAcceleration = true
                accelerationUpdated = true
                maybePushSample(nowNanos)
            }
            Sensor.TYPE_GYROSCOPE -> {
                lastGyroscope = computeMagnitude(event.values)
                hasGyroscope = true
                gyroscopeUpdated = true
                maybePushSample(nowNanos)
            }
        }
    }

    override fun onAccuracyChanged(sensor: Sensor?, accuracy: Int) = Unit

    override fun onCleared() {
        super.onCleared()
        sensorManager?.unregisterListener(this)
    }
}
