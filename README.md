# Contextaware Sensor App 
Context Aware App zur Erkennung von Human Activity-Features und Aufzeichnung von Sensordaten für das Clustering von Bewegungsdaten der Carreranbahn. 
## Funktionen
Die Anwendung unterstützt folgene Funktionen: 
- Sensor-Werte auslesen und  in Features (Windows) sammeln
- Live-Diagram zur Veranschaulichung der Sensorwerte von Gyroskop und Accelerometer
- Abspeichern der Features
- Bei Bedarf (nötige Funktion der App für unseren Anwendungsfall ) können Daten in CSV-Daten gepackt und versendet werden.
- App labelt Daten und speichert diese bei Export in `har_features.csv` (Feature Modus) oder in `raw_sensor_data.csv`(Rohdaten-Modus) ab
- GPS-Sensordaten werden erfasst und die wichtigsten Attribute (Geschwindigkeit, Accuracy etc.) angezeigt. 
- App sendet Koordinaten an Open-Street-Map und erhält Adresse -> nächstgelegener Straßennamen wird angezeigt 
- Aktivitätenerkennung per WEKA-Trainiertem Entscheidungsbaum. Leider noch kein DHMM Algorithmus eingebaut

## Milestone 3
Die Idee die wir in Milestone 3 hatten, war es eine App zu entwickeln die erkennt ob man Fahrrad fährt und daraufhin einen Timer zu starten bzw zu stoppen. Die Problemstellung die wir versuchen zu Beheben ist, dass viele Menschen versuchen Fahrrad zu fahren aber die Zeit nicht genau getrackt wird, weil man durchaus auch mal eine Pause macht und sich setzt, um durchzuatmen. In vielen Apps wird dann aber keine Pause eingetragen, sondern die Zeit läuft weiter. So ist sie am Ende nicht mehr die aktuelle Trainingszeit sondern eher die Zeit in der man sein Fahrrad dabei hatte. 
Ziel war es daher einen Timer zu integrieren, der nur startet wenn die App erkennt dass Fahrrad gefahren wird. Zur einfacheren Veranschaulichung haben wir ein weiteres Dashboard hinzugefügt, welches den Timer startet wenn die App erkennt dass man läuft, zur einfacheren Veranschaulichung und Testung. 

## Sensoren die in dieser App verwendet werden:
### Physische Sensoren
- Gyroskop
- Accelerometer
- GPS-Sensor
### Geräte extern
- OpenStreetMap API
### Higher Level Kontext
- App fusioniert Daten aus dem Gyroskop und Beschleunigungssensor wandelt dieser per Descision Tree in Labels um, den aktuellen Kontext zu verstehen und nur beim Radfahren den Timer zu starten. Aktuell ist ein zweiter Timer integriert um Laufen zu erkennen, das dient nur zu Debug-Zwecken. 
