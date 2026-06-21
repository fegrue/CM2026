package com.example.sensorapplication.sensors

data class FeatureWindow(
    val timestamp: Long,
    val label: ActivityLabel,
    val features: FloatArray
) {
    override fun equals(other: Any?): Boolean {
        if (this === other) return true
        if (other !is FeatureWindow) return false
        return timestamp == other.timestamp && label == other.label && features.contentEquals(other.features)
    }

    override fun hashCode(): Int {
        var result = timestamp.hashCode()
        result = 31 * result + label.hashCode()
        result = 31 * result + features.contentHashCode()
        return result
    }
}
