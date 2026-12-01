# Yamaha E-Bike BMS Emulator (36V / 10S)

[![Platform](https://img.shields.io/badge/Platform-Arduino%20Nano-00979D?style=flat-square&logo=arduino&logoColor=white)](https://www.arduino.cc/)
[![Protocol](https://img.shields.io/badge/Protocol-UART%202400%208E1-d97706?style=flat-square)](#4-wichtige-code-stellen-erkl%C3%A4rt)
[![Battery](https://img.shields.io/badge/Battery-10S%20Li--Ion%20(36V)-22c55e?style=flat-square)](#5-dokumentierte-arbeitsschritte-build-log)
[![License](https://img.shields.io/badge/License-MIT-blue?style=flat-square)](LICENSE)

Ein Arduino-basierter **Protokoll-Emulator („Dongle“)** für proprietäre 36V-Yamaha-E-Bike-Akkusystems.  
Dieses Projekt ersetzt die originale, gesperrte Yamaha-BMS-Elektronik durch ein offenes **Smart Bluetooth BMS** und einen **Arduino Nano**, der dem Yamaha-Mittelmotor alle **250 ms** ein gültiges 19-Byte-Datenpaket inklusive Prüfsumme über einen Optokoppler liefert – inklusive präziser **WS2812B-Ladestandsanzeige** im Originalgehäuse.

<p align="center">
  <img src="docs/images/06_rainbow_fuel_gauge.jpg" alt="Yamaha E-Bike Akku mit WS2812B Rainbow Fuel Gauge" width="520">
</p>

> [!WARNING]
> **Sicherheitshinweis:** Arbeiten an 36V/42V-Lithium-Ionen-Akkupacks bergen bei Kurzschluss oder falscher Verkabelung erhebliche Brand- und Verletzungsgefahr. Dieses Repository dient ausschließlich zu Dokumentations-, Forschungs- und Lernzwecken. Jeder Nachbau erfolgt auf eigene Gefahr.

---

## Inhaltsverzeichnis

- [1. Was macht dieses Projekt?](#1-was-macht-dieses-projekt)
- [2. Hardware & Schaltplan](#2-hardware--schaltplan)
- [3. Bedienung & Inbetriebnahme](#3-bedienung--inbetriebnahme)
- [4. Wichtige Code-Stellen erklärt](#4-wichtige-code-stellen-erkl%C3%A4rt)
- [5. Dokumentierte Arbeitsschritte (Build Log)](#5-dokumentierte-arbeitsschritte-build-log)
- [6. Fazit & Praxistest](#6-fazit--praxistest)
- [7. Repository-Struktur](#7-repository-struktur)

---

## 1. Was macht dieses Projekt?

Moderne Yamaha-E-Bike-Motoren kommunizieren über eine serielle Datenleitung mit dem Original-BMS (Battery Management System) des Akkus. Erhält der Motor nicht regelmäßig ein gültiges Datenpaket mit korrekter Prüfsumme, verweigert er die Unterstützung und geht in den Fehlerzustand.

Bei einem defekten Original-BMS oder beim Bau eines eigenen 10S-Akkupacks blockiert diese Sperre das gesamte Fahrrad. Dieses Projekt löst das Problem in zwei Ebenen:

1. **Schutz & Überwachung durch ein Smart Bluetooth BMS:** Übernimmt das sichere Laden/Entladen, Zellbalancing und die Live-Überwachung per Smartphone-App.
2. **Protokoll-Emulation durch einen Arduino Nano:**
   - Misst die aktuelle Akkuspannung über einen Spannungsteiler (`100 kΩ / 10 kΩ`).
   - Glättet Spannungseinbrüche unter Last (*Voltage Sag*) mit einem digitalen Low-Pass-Filter.
   - Rechnet die Spannung anhand einer nicht-linearen Li-Ion-Entladekurve in einen präzisen Prozentwert (`0–100 %`) um.
   - Sendet alle **250 ms** das vollständige 19-Byte-Yamaha-Telegramm (`2400 Baud, 8E1`) galvanisch getrennt über einen Optokoppler an den Motor.
   - Steuert **4 adressierbare WS2812B-LEDs** als optische Ladestandsanzeige hinter dem originalen Yamaha-Sichtfenster.

---

## 2. Hardware & Schaltplan

### Schaltplan

<p align="center">
  <img src="hardware/schematic.jpg" alt="Schaltplan Yamaha Hacking Dongle" width="760">
</p>

> Die hochauflösende Vektor-/PDF-Version liegt unter [`hardware/schematic.pdf`](hardware/schematic.pdf).

### Komponentenliste

| Komponente | Spezifikation / Wert | Aufgabe im System |
| :--- | :--- | :--- |
| **Mikrocontroller** | Arduino Nano (5V Logik) | Spannungsmessung, Filterung, Protokoll-Emulation & LED-Steuerung |
| **BMS** | 10S Smart Bluetooth BMS | Zellschutz, Balancing & App-Telemetrie |
| **Spannungswandler** | DC-DC Step-Down (Buck Converter) | Regelt 30–42 V Akkuspannung auf Arduino `VIN` herunter |
| **Spannungsteiler** | `100 kΩ` + `10 kΩ` Widerstand | Skaliert 42 V auf < 5 V für Pin `A0` (kalibrierter Faktor `10.78`) |
| **Signal-Isolation** | Optokoppler + `1 kΩ` Vorwiderstand | Galvanische Trennung zwischen Arduino `D1/TX` und E-Bike-Datenleitung |
| **Fuel Gauge** | 4× WS2812B RGB-LEDs | Visuelle Ladestandsanzeige am Gehäuse |
| **Schalter** | Kippschalter | Trennt/schaltet die Versorgung des Emulators |

### Pinbelegung (Arduino Nano)

| Pin | Funktion | Beschreibung |
| :--- | :--- | :--- |
| `VIN` / `GND` | Stromversorgung | Ausgang vom Step-Down-Wandler |
| `A0` | `VOLT_PIN` | Analoge Spannungsmessung über den `100 kΩ / 10 kΩ` Teiler |
| `D1 (TX)` | Yamaha UART TX | Serielle Datenleitung (`2400 Baud, 8E1`) über `1 kΩ` an den Optokoppler |
| `D4` | `LED_PIN` | Datenleitung (`DIN`) für die 4× WS2812B-LEDs |

---

## 3. Bedienung & Inbetriebnahme

### Firmware aufspielen

1. **Arduino IDE** öffnen und über den Library Manager die Bibliothek **`FastLED`** installieren.
2. Den finalen Sketch öffnen:  
   [`firmware/yamaha_bms_emulator_final/yamaha_bms_emulator_final.ino`](firmware/yamaha_bms_emulator_final/yamaha_bms_emulator_final.ino)
3. Board auf **Arduino Nano** stellen und den Sketch flashen.
4. *(Wichtig bei eigenem Nachbau)*: Echte Akkuspannung mit einem Multimeter messen und gegebenenfalls `TEILER_FAKTOR` (Standard: `10.78`) feinjustieren, damit die gemessene Spannung exakt mit der Realität übereinstimmt.

### Bedienung im Alltag & LED-Codes

* **Einschalten:** Sobald der Akku bzw. der Schalter aktiviert wird, blitzen alle 4 LEDs beim Booten kurz **weiß** auf. Danach übernimmt der Emulator automatisch die Kommunikation mit dem Yamaha-Display und -Motor.
* **Ladestand direkt am Akku ablesen (10%-Schritte):**

| Ladestand | Aktive LEDs | Farbe / Effekt | Bedeutung |
| :--- | :---: | :--- | :--- |
| **90 % – 100 %** | 4 LEDs | Regenbogen-Welle | Akku voll / nahezu voll |
| **80 % – 89 %** | 4 LEDs | Grün | Sehr guter Ladestand |
| **70 % – 79 %** | 4 LEDs | Gelb-Grün | Guter Ladestand |
| **60 % – 69 %** | 3 LEDs | Gelb-Grün | Solide Restkapazität |
| **50 % – 59 %** | 3 LEDs | Gelb | Halb voll |
| **40 % – 49 %** | 2 LEDs | Orange | Unter der Hälfte |
| **30 % – 39 %** | 2 LEDs | Rot-Orange | Bald laden |
| **20 % – 29 %** | 1 LED | Rot-Orange | Niedriger Ladestand |
| **10 % – 19 %** | 1 LED | Rot | Reserve |
| **0 % – 9 %** | 1 LED | **Rot blinkend (300 ms)** | Kritisch – Akku umgehend laden |

---

## 4. Wichtige Code-Stellen erklärt

Die finale Firmware liegt in [`yamaha_bms_emulator_final.ino`](firmware/yamaha_bms_emulator_final/yamaha_bms_emulator_final.ino) (204 Zeilen). Nach einer ersten Version ohne Glättung und einer V2 mit `millis()`-Timing löst die finale Version drei entscheidende technische Probleme:

### 1. Serielles Protokoll & 19-Byte-Frame (`2400 Baud, 8E1`)

```cpp
// data[4] ist der Akku-Stand in %, data[18] ist die Prüfsumme
byte data[] = {0xFF,0xFF,0x0E,0x06,0x64,0x19,0x01,0x7F,0x7F,0x7F,0x2A,0xF8,0x01,0x18,0x11,0x80,0x7F,0x7F,0x00};

void setup() {
  // 2400 Baud, 8 Data Bits, Even Parity, 1 Stop Bit
  Serial.begin(2400, SERIAL_8E1);
}
```
* **Erklärung:** Der Yamaha-Motor erwartet kein einfaches Standard-UART (`8N1`), sondern zwingend **Even Parity (`SERIAL_8E1`)** bei exakt **2400 Baud**. In diesem 19-Byte-Paket steht der berechnete Prozentwert an Index `data[4]` und die Prüfsumme am Ende bei `data[18]`.

### 2. Dynamische Checksumme (`chksum()`)

```cpp
byte chksum() {
  int _t = data[0];
  for (byte i = 17; i > 0; i--) {
    _t = _t - data[i];
  }
  return ((_t % 256) + 256);
}
```
* **Erklärung:** Da sich `data[4]` (der Akkustand in %) während der Fahrt laufend ändert, muss die Prüfsumme vor jedem Senden neu berechnet werden. Stimmt `data[18]` nicht exakt, verwirft der Motor das Paket.

### 3. Der 98/2 Low-Pass-Filter („Software-Stoßdämpfer“)

```cpp
if (firstRead) {
  smoothedVoltage = measuredVoltage; // Beim Start sofort den echten Wert nehmen
  firstRead = false;
} else {
  // 98% alter Wert, 2% neuer Wert -> verhindert starkes Schwanken am Berg
  smoothedVoltage = (smoothedVoltage * 0.98) + (measuredVoltage * 0.02);
}
```
* **Erklärung:** Bei steilen Anstiegen zieht der Motor hohen Strom, wodurch die Akkuspannung kurzzeitig einbricht (*Voltage Sag*). Ohne Filter würde die Prozentanzeige am Display sofort abstürzen und an der Ampel wieder hochschnellen. Durch die exponentielle Glättung (`98 %` Altgewicht / `2 %` Neugewicht alle 100 ms) bleibt die Anzeige träge und realistisch – nur beim allerersten Einschalten (`firstRead`) wird sofort der echte Wert übernommen.

### 4. Nicht-lineare Li-Ion-Entladekurve (`getBatteryPercentage()`)

```cpp
int getBatteryPercentage(float v) {
  if (v >= 41.2) return 100;
  if (v >= 40.2) return mapFloat(v, 40.2, 41.2, 90, 100);
  // ...
  if (v >= 37.0) return mapFloat(v, 37.0, 38.3, 60, 70);
  if (v >= 36.0) return mapFloat(v, 36.0, 37.0, 50, 60); // 36.0V = exakt 50%
  if (v >= 35.0) return mapFloat(v, 35.0, 36.0, 40, 50);
  // ...
  return 0;
}
```
* **Erklärung:** Lithium-Ionen-Zellen entladen sich nicht linear. Im mittleren Spannungsbereich („Bauch“ zwischen `38.3 V` und `33.8 V`) steckt die meiste Kapazität, während die Spannung unter `32.5 V` sehr schnell abfällt. Die stückweise lineare Interpolation bildet diese echte Zellchemie sauber ab.

### 5. Blockierungsfreies Multitasking mit `millis()`

```cpp
if (currentMillis - previousMillisVoltage >= 100) { ... } // Spannung alle 100 ms
if (currentMillis - previousMillisLED >= 50)      { ... } // LEDs alle 50 ms
if (currentMillis - previousMillisYamaha >= 250)  { ... } // Yamaha-Frame exakt alle 250 ms
```
* **Erklärung:** Statt blockierender `delay()`-Aufrufe laufen Spannungsmessung, flüssige Regenbogen-/Blink-Animationen und das strikte 250-ms-Polling des Yamaha-Motors komplett parallel und störungsfrei.

---

## 5. Dokumentierte Arbeitsschritte (Build Log)

Der gesamte Umbau vom defekten/gesperrten Original-Akku bis zum getesteten Gesamtsystem lief in 8 Schritten ab:

### Schritt 1: Original-BMS entfernen
Ausbau der originalen Yamaha-BMS-Platine aus dem Akkupack und Freilegen der Zellen-Abgriffe.

<img src="docs/images/01_original_bms_removal.jpg" alt="Original-BMS entfernt" width="460">

### Schritt 2: Balancer-Kabelbaum vorbereiten
Aufbau und ordentliche Verlegung des 10S-Balancer-Kabelbaums entlang des Zellblocks für das neue BMS.

<img src="docs/images/02_balancer_wiring.jpg" alt="Balancer-Kabelbaum" width="460">

### Schritt 3: Smart Bluetooth BMS verbauen & verkabeln
Integration des neuen 10S-Smart-BMS inklusive Temperatur-Sensoren und Hauptstromleitungen auf dem Zellpack.

<img src="docs/images/03_smart_bms_installed.jpg" alt="Smart BMS verkabelt" width="460">

### Schritt 4: Arduino-Steuerung & Schaltkreis testen
Aufbau von Step-Down-Wandler, Spannungsteiler, Optokoppler und Arduino Nano am offenen Gehäuse zum Flashen und Testen der seriellen Kommunikation.

<img src="docs/images/04_arduino_bench_test.jpg" alt="Arduino Bench Test" width="460">

### Schritt 5: Kabelmanagement & Gehäuse-Integration
Sauberes Bündeln der Steuer- und Sensorleitungen, damit die gesamte Zusatz-Elektronik sicher und vibrationsfest ins Original-Gehäuse passt.

<img src="docs/images/05_cable_management.jpg" alt="Kabelmanagement im Gehäuse" width="460">

### Schritt 6: Finale Montage & WS2812B Fuel Gauge
Die 4 WS2812B-LEDs sitzen exakt hinter dem originalen Yamaha-Sichtfenster und zeigen den Zustand direkt an (hier im 90–100 % Rainbow-Modus).

<img src="docs/images/06_rainbow_fuel_gauge.jpg" alt="Fertiges Gehäuse mit LEDs" width="460">

### Schritt 7: App-Telemetrie & Zellbalancing prüfen
Kontrolle aller 10 Zellspannungen in der Smart-BMS-App unter Last (`-147.9 W` / `4.2 A`): Alle Zellen laufen sauber balanciert mit einer maximalen Abweichung von nur `Δ 0.014 V`.

<img src="docs/images/07_smart_bms_app.jpg" alt="Smart BMS App Telemetrie" width="420">

### Schritt 8: Kapazitätstest unter Volllast
Abschließender Entladetest an einer elektronischen Last bei konstant **150 W**: Gemessene nutzbare Kapazität von **394,148 Wh (`10,913 Ah`)** ohne Abschaltungen oder Überhitzung.

<img src="docs/images/08_capacity_test_394wh.jpg" alt="Kapazitätstest 394 Wh" width="420">

---

## 6. Fazit & Praxistest

Das System wurde anschließend im realen Fahrbetrieb getestet und hat die Erwartungen voll erfüllt:

* **100 % Akzeptanz:** Der Yamaha-Mittelmotor akzeptiert den DIY-Akku ohne Fehlermeldung oder Abbrüche.
* **Härtetest bestanden:** Über **750 Höhenmeter Dauersteigung** am Stück ohne Verbindungsabbruch oder sprunghafte Reichweitenberechnung.
* **Stabile Anzeige:** Der `98/2`-Filter eliminiert Voltage-Sag-Sprünge am Berg zuverlässig.
* **Verifizierte Hardware:** `394,15 Wh` gemessene Kapazität und `0,014 V` Zelldifferenz im Smart-BMS-Monitoring.

---

## 7. Repository-Struktur

```text
yamaha-ebike-bms-emulator/
├── README.md
├── LICENSE
├── .gitignore
├── firmware/
│   ├── yamaha_bms_emulator_final/
│   │   └── yamaha_bms_emulator_final.ino   # Finale Firmware (Filter + Entladekurve + 10%-LEDs)
│   └── archive/
│       └── yamaha_bms_emulator_v2_250ms.ino      # Frühere Version ohne 98/2-Filter
├── hardware/
│   ├── schematic.jpg                             # Schaltplan (Übersicht)
│   └── schematic.pdf                             # Schaltplan (PDF)
└── docs/
    └── images/                                   # Dokumentierte Build-Log-Fotos (Schritt 1–8)
```

---

<p align="center">
  Erstellt von <strong>Nik (Techi)</strong> · <a href="https://t3chi.dev">t3chi.dev</a> · <a href="https://github.com/Nik-Techi">GitHub</a>
</p>
