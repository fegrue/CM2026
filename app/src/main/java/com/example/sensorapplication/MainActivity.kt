package com.example.sensorapplication

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import com.example.sensorapplication.sensors.SensorDashboard
import com.example.sensorapplication.ui.theme.SensorApplicationTheme

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        setContent {
            SensorApplicationTheme {
                SensorDashboard()
            }
        }
    }
}
