package com.example.sensorapplication.ui

import androidx.compose.material3.NavigationBar
import androidx.compose.material3.NavigationBarItem
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.navigation.NavDestination.Companion.hierarchy
import androidx.navigation.NavGraph.Companion.findStartDestination
import androidx.navigation.compose.NavHost
import androidx.navigation.compose.composable
import androidx.navigation.compose.currentBackStackEntryAsState
import androidx.navigation.compose.rememberNavController
import androidx.lifecycle.viewmodel.compose.viewModel
import com.example.sensorapplication.sensors.SensorDashboard
import com.example.sensorapplication.sensors.SensorViewModel

sealed class Screen(val route: String, val label: String) {
    object Monitor : Screen("monitor", "Monitor")
    object Cycling : Screen("cycling", "Fahrrad")
    object Running : Screen("running", "Laufen")
    object Recording : Screen("recording", "Aufnahme")
    object Data : Screen("data", "Daten")
}

private val screens = listOf(Screen.Monitor, Screen.Cycling, Screen.Running, Screen.Recording, Screen.Data)

@Composable
fun AppNavigation(sensorViewModel: SensorViewModel = viewModel()) {
    val navController = rememberNavController()
    val viewModel = sensorViewModel

    Scaffold(
        bottomBar = {
            NavigationBar {
                val navBackStackEntry by navController.currentBackStackEntryAsState()
                val currentDestination = navBackStackEntry?.destination
                screens.forEach { screen ->
                    NavigationBarItem(
                        label = { Text(screen.label) },
                        selected = currentDestination?.hierarchy?.any { it.route == screen.route } == true,
                        icon = {},
                        onClick = {
                            navController.navigate(screen.route) {
                                popUpTo(navController.graph.findStartDestination().id) { saveState = true }
                                launchSingleTop = true
                                restoreState = true
                            }
                        }
                    )
                }
            }
        }
    ) { innerPadding ->
        NavHost(navController = navController, startDestination = Screen.Monitor.route) {
            composable(Screen.Monitor.route) {
                SensorDashboard(viewModel = viewModel, contentPadding = innerPadding)
            }
            composable(Screen.Cycling.route) {
                CyclingScreen(viewModel = viewModel, contentPadding = innerPadding)
            }
            composable(Screen.Running.route) {
                RunningScreen(viewModel = viewModel, contentPadding = innerPadding)
            }
            composable(Screen.Recording.route) {
                RecordingScreen(viewModel = viewModel, contentPadding = innerPadding)
            }
            composable(Screen.Data.route) {
                DataScreen(viewModel = viewModel, contentPadding = innerPadding)
            }
        }
    }
}
