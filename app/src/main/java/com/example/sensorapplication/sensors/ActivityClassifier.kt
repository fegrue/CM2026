package com.example.sensorapplication.sensors

object ActivityClassifier {

    // Feature-Index-Referenz (aus FeatureExtractor, 0-basiert):
    //  0=acc_x_mean  1=acc_x_std  2=acc_x_min  3=acc_x_max
    //  4=acc_y_mean  5=acc_y_std  6=acc_y_min  7=acc_y_max
    //  8=acc_z_mean  9=acc_z_std 10=acc_z_min 11=acc_z_max
    // 12=gyro_x_mean ...

    // Klassen-Mapping (WEKA-Reihenfolge aus dem Trainingsdatensatz):
    //   p=0 → STILLSTAND
    //   p=1 → LAUFEN
    // Anpassen falls die Reihenfolge in WEKA anders war.
    private val LABEL_MAP = arrayOf(
        ActivityLabel.STILLSTAND,
        ActivityLabel.LAUFEN
    )

    fun classify(features: FloatArray): ActivityLabel {
        val i: Array<Any?> = Array(features.size) { idx -> features[idx].toDouble() }
        val p = wekaClassify(i).toInt()
        return LABEL_MAP.getOrElse(p) { ActivityLabel.UNKNOWN }
    }

    // Von WEKA J48 generierter Entscheidungsbaum (unverändert übernommen)
    private fun wekaClassify(i: Array<Any?>): Double {
        var p = Double.NaN
        if (i[5] == null) {
            p = 0.0
        } else if ((i[5] as Double) <= 0.62121385) {
            p = 0.0
        } else if ((i[5] as Double) > 0.62121385) {
            p = 1.0
        }
        return p
    }
}
