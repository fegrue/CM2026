package com.example.sensorapplication.sensors

import android.Manifest
import android.annotation.SuppressLint
import android.app.Application
import android.content.pm.PackageManager
import android.hardware.Sensor
import android.hardware.SensorEvent
import android.hardware.SensorEventListener
import android.hardware.SensorManager
import android.location.Location
import android.os.Looper
import android.os.SystemClock
import androidx.core.content.ContextCompat
import androidx.lifecycle.AndroidViewModel
import androidx.lifecycle.viewModelScope
import com.google.android.gms.location.FusedLocationProviderClient
import com.google.android.gms.location.LocationCallback
import com.google.android.gms.location.LocationRequest
import com.google.android.gms.location.LocationResult
import com.google.android.gms.location.LocationServices
import com.google.android.gms.location.Priority
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import org.json.JSONObject
import java.net.HttpURLConnection
import java.net.URL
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

    private val fusedLocationClient: FusedLocationProviderClient =
        LocationServices.getFusedLocationProviderClient(application)

    private val _gpsLocation = MutableStateFlow<Location?>(null)
    val gpsLocation: StateFlow<Location?> = _gpsLocation.asStateFlow()

    private val _gpsSpeed = MutableStateFlow(0f)
    val gpsSpeed: StateFlow<Float> = _gpsSpeed.asStateFlow()

    private val _locationName = MutableStateFlow("—")
    val locationName: StateFlow<String> = _locationName.asStateFlow()

    private var lastNominatimLat = Double.NaN
    private var lastNominatimLon = Double.NaN

    private val locationCallback = object : LocationCallback() {
        override fun onLocationResult(result: LocationResult) {
            val loc = result.lastLocation ?: return
            _gpsLocation.value = loc
            _gpsSpeed.value = if (loc.hasSpeed()) loc.speed else 0f
            maybeUpdateNominatim(loc.latitude, loc.longitude)
        }
    }

    // Live monitor
    private val _samples = MutableStateFlow<List<SensorSample>>(emptyList())
    val samples: StateFlow<List<SensorSample>> = _samples.asStateFlow()

    private val _latestSample = MutableStateFlow<SensorSample?>(null)
    val latestSample: StateFlow<SensorSample?> = _latestSample.asStateFlow()

    private val history = ArrayDeque<SensorSample>(HISTORY_LIMIT)

    // Recording state
    private val _isRecording = MutableStateFlow(false)
    val isRecording: StateFlow<Boolean> = _isRecording.asStateFlow()

    private val _recordingMode = MutableStateFlow(RecordingMode.FEATURES)
    val recordingMode: StateFlow<RecordingMode> = _recordingMode.asStateFlow()

    private val _currentLabel = MutableStateFlow(ActivityLabel.STILLSTAND)
    val currentLabel: StateFlow<ActivityLabel> = _currentLabel.asStateFlow()

    private val _classificationResult = MutableStateFlow<ActivityLabel>(ActivityLabel.UNKNOWN)
    val classificationResult: StateFlow<ActivityLabel> = _classificationResult.asStateFlow()

    private val _isCycling = MutableStateFlow(false)
    val isCycling: StateFlow<Boolean> = _isCycling.asStateFlow()

    private val _cyclingElapsedSeconds = MutableStateFlow(0L)
    val cyclingElapsedSeconds: StateFlow<Long> = _cyclingElapsedSeconds.asStateFlow()

    private val _isRunning = MutableStateFlow(false)
    val isRunning: StateFlow<Boolean> = _isRunning.asStateFlow()

    private val _runningElapsedSeconds = MutableStateFlow(0L)
    val runningElapsedSeconds: StateFlow<Long> = _runningElapsedSeconds.asStateFlow()

    private val _recordedRawSamples = MutableStateFlow<List<RawSensorSample>>(emptyList())
    val recordedRawSamples: StateFlow<List<RawSensorSample>> = _recordedRawSamples.asStateFlow()

    private val _recordedWindows = MutableStateFlow<List<FeatureWindow>>(emptyList())
    val recordedWindows: StateFlow<List<FeatureWindow>> = _recordedWindows.asStateFlow()

    private val rawBuffer = mutableListOf<RawSensorSample>()
    private val windowBuffer = ArrayDeque<RawSensorSample>(FeatureExtractor.WINDOW_SIZE)

    // Raw sensor state
    private var lastAccX = 0f; private var lastAccY = 0f; private var lastAccZ = 0f
    private var lastGyroX = 0f; private var lastGyroY = 0f; private var lastGyroZ = 0f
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
        startCyclingTimer()
        startLocationUpdates()
    }

    private fun startCyclingTimer() {
        viewModelScope.launch {
            classificationResult.collect { label ->
                _isCycling.value = label == ActivityLabel.RADFAHREN
                _isRunning.value = label == ActivityLabel.LAUFEN
            }
        }
        viewModelScope.launch {
            while (true) {
                delay(1_000L)
                if (_isCycling.value) _cyclingElapsedSeconds.value++
                if (_isRunning.value) _runningElapsedSeconds.value++
            }
        }
    }

    fun resetCyclingTimer() {
        _cyclingElapsedSeconds.value = 0L
    }

    fun resetRunningTimer() {
        _runningElapsedSeconds.value = 0L
    }

    @SuppressLint("MissingPermission")
    fun startLocationUpdates() {
        val ctx = getApplication<Application>()
        val hasFine = ContextCompat.checkSelfPermission(ctx, Manifest.permission.ACCESS_FINE_LOCATION) ==
                PackageManager.PERMISSION_GRANTED
        val hasCoarse = ContextCompat.checkSelfPermission(ctx, Manifest.permission.ACCESS_COARSE_LOCATION) ==
                PackageManager.PERMISSION_GRANTED
        if (!hasFine && !hasCoarse) return

        val request = LocationRequest.Builder(Priority.PRIORITY_HIGH_ACCURACY, 2_000L)
            .setMinUpdateDistanceMeters(5f)
            .build()
        fusedLocationClient.requestLocationUpdates(request, locationCallback, Looper.getMainLooper())
    }

    private fun maybeUpdateNominatim(lat: Double, lon: Double) {
        val distLat = kotlin.math.abs(lat - lastNominatimLat)
        val distLon = kotlin.math.abs(lon - lastNominatimLon)
        if (!lastNominatimLat.isNaN() && distLat < 0.0005 && distLon < 0.0005) return
        lastNominatimLat = lat
        lastNominatimLon = lon

        viewModelScope.launch(Dispatchers.IO) {
            try {
                val url = URL("https://nominatim.openstreetmap.org/reverse?lat=$lat&lon=$lon&format=json")
                val conn = url.openConnection() as HttpURLConnection
                conn.setRequestProperty("User-Agent", "SensorApp/1.0 (context-aware project)")
                conn.connectTimeout = 5_000
                conn.readTimeout = 5_000
                val body = conn.inputStream.bufferedReader().readText()
                conn.disconnect()
                val json = JSONObject(body)
                val address = json.optJSONObject("address")
                val name = buildLocationName(address)
                _locationName.value = name
            } catch (_: Exception) {
                // Kein Update bei Netzwerkfehler
            }
        }
    }

    private fun buildLocationName(address: JSONObject?): String {
        if (address == null) return "Unbekannt"
        val leisure = address.optString("leisure")
        val road = address.optString("road")
        val suburb = address.optString("suburb")
        val city = address.optString("city").ifEmpty { address.optString("town") }
        val parts = mutableListOf<String>()
        if (leisure.isNotEmpty()) parts.add(leisure.replaceFirstChar { it.uppercase() })
        else if (road.isNotEmpty()) parts.add(road)
        if (suburb.isNotEmpty()) parts.add(suburb)
        else if (city.isNotEmpty()) parts.add(city)
        return parts.joinToString(" · ").ifEmpty { "Unbekannt" }
    }

    override fun onCleared() {
        super.onCleared()
        sensorManager?.unregisterListener(this)
        fusedLocationClient.removeLocationUpdates(locationCallback)
    }

    fun startRecording() {
        rawBuffer.clear()
        windowBuffer.clear()
        _isRecording.value = true
    }

    fun stopRecording() {
        _isRecording.value = false
    }

    fun setLabel(label: ActivityLabel) {
        _currentLabel.value = label
    }

    fun setRecordingMode(mode: RecordingMode) {
        _recordingMode.value = mode
    }

    fun clearRecordings() {
        rawBuffer.clear()
        _recordedRawSamples.value = emptyList()
        _recordedWindows.value = emptyList()
    }

    private fun registerSensors() {
        sensorManager ?: return
        accelerometerSensor?.also {
            sensorManager.registerListener(this, it, SensorManager.SENSOR_DELAY_GAME)
        }
        gyroscopeSensor?.also {
            sensorManager.registerListener(this, it, SensorManager.SENSOR_DELAY_GAME)
        }
    }

    private fun pushSample() {
        val accMag = computeMagnitude(lastAccX, lastAccY, lastAccZ)
        val gyroMag = computeMagnitude(lastGyroX, lastGyroY, lastGyroZ)
        val now = System.currentTimeMillis()

        val sample = SensorSample(timestamp = now, accelerometer = accMag, gyroscope = gyroMag)
        if (history.size >= HISTORY_LIMIT) history.removeFirst()
        history.addLast(sample)
        _samples.value = history.toList()
        _latestSample.value = sample

        val rawSample = RawSensorSample(now, lastAccX, lastAccY, lastAccZ, lastGyroX, lastGyroY, lastGyroZ)

        if (_isRecording.value) {
            when (_recordingMode.value) {
                RecordingMode.RAW -> {
                    rawBuffer.add(rawSample)
                    _recordedRawSamples.value = rawBuffer.toList()
                }
                RecordingMode.FEATURES -> addToWindowBuffer(rawSample)
            }
        } else {
            addToWindowBuffer(rawSample)
        }
    }

    private fun addToWindowBuffer(sample: RawSensorSample) {
        if (windowBuffer.size >= FeatureExtractor.WINDOW_SIZE) {
            windowBuffer.removeFirst()
        }
        windowBuffer.addLast(sample)

        if (windowBuffer.size == FeatureExtractor.WINDOW_SIZE) {
            val features = FeatureExtractor.extract(windowBuffer.toList())
            _classificationResult.value = ActivityClassifier.classify(features)

            if (_isRecording.value && _recordingMode.value == RecordingMode.FEATURES) {
                val window = FeatureWindow(
                    timestamp = sample.timestamp,
                    label = _currentLabel.value,
                    features = features
                )
                _recordedWindows.value = _recordedWindows.value + window
                windowBuffer.clear()
            }
        }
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

    private fun computeMagnitude(x: Float, y: Float, z: Float): Float =
        sqrt(x * x + y * y + z * z)

    override fun onSensorChanged(event: SensorEvent) {
        val nowNanos = SystemClock.elapsedRealtimeNanos()
        when (event.sensor.type) {
            Sensor.TYPE_ACCELEROMETER -> {
                lastAccX = event.values[0]; lastAccY = event.values[1]; lastAccZ = event.values[2]
                hasAcceleration = true
                accelerationUpdated = true
                maybePushSample(nowNanos)
            }
            Sensor.TYPE_GYROSCOPE -> {
                lastGyroX = event.values[0]; lastGyroY = event.values[1]; lastGyroZ = event.values[2]
                hasGyroscope = true
                gyroscopeUpdated = true
                maybePushSample(nowNanos)
            }
        }
    }

    override fun onAccuracyChanged(sensor: Sensor?, accuracy: Int) = Unit
}
