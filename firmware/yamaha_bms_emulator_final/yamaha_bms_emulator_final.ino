#include <FastLED.h>

// --- LED KONFIGURATION ---
#define LED_PIN     4
#define NUM_LEDS    4
#define BRIGHTNESS  204
#define LED_TYPE    WS2812B
#define COLOR_ORDER GRB

CRGB leds[NUM_LEDS];

// --- KALIBRIERUNG SPANNUNGSTEILER ---
#define VOLT_PIN    A0
const float TEILER_FAKTOR = 10.78; 
const float V_REF = 5.0;          

// --- YAMAHA PROTOKOLL DATEN ---
// data[4] ist der Akku-Stand in %, data[18] ist die Prüfsumme
byte data[] = {0xFF,0xFF,0x0E,0x06,0x64,0x19,0x01,0x7F,0x7F,0x7F,0x2A,0xF8,0x01,0x18,0x11,0x80,0x7F,0x7F,0x00};

// --- TIMER & VARIABLEN ---
unsigned long previousMillisLED = 0;
unsigned long previousMillisYamaha = 0;
unsigned long previousMillisVoltage = 0;
uint8_t rainbowHue = 0;

// --- FILTER VARIABLEN ---
float smoothedVoltage = 0.0;
bool firstRead = true;

void setup() {
  // START YAMAHA KOMMUNIKATION auf Pin TX (Pin 1)
  // 2400 Baud, 8 Data Bits, Even Parity, 1 Stop Bit
  Serial.begin(2400, SERIAL_8E1);
  
  // LEDs STARTEN
  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS).setCorrection(TypicalLEDStrip);
  FastLED.setBrightness(BRIGHTNESS);
  
  // Start-Animation (Kurz Weiß aufblitzen)
  fill_solid(leds, NUM_LEDS, CRGB::White);
  FastLED.show();
  delay(500);
  FastLED.clear();
  FastLED.show();
}

// --- YAMAHA PRÜFSUMME BERECHNEN ---
byte chksum(){ 
  int _t = data[0]; 
  for(byte i = 17; i > 0; i--){ 
    _t = _t - data[i]; 
  } 
  return ((_t % 256) + 256); 
}

// --- YAMAHA DATEN SENDEN ---
void sendData(){
  for(byte i = 0; i <= 18; i++){ 
    Serial.write(data[i]); 
  }
}

void loop() {
  unsigned long currentMillis = millis();

  // ---------------------------------------------------------
  // BLOCK 1: SPANNUNG MESSEN & DÄMPFEN (Alle 100ms)
  // ---------------------------------------------------------
  if (currentMillis - previousMillisVoltage >= 100) {
    previousMillisVoltage = currentMillis;
    
    // 10 schnelle Messungen gegen elektrisches Rauschen
    float rawVoltage = 0;
    for(int i=0; i<10; i++) {
      rawVoltage += analogRead(VOLT_PIN);
    }
    
    // Echte Spannung berechnen
    float measuredVoltage = ((rawVoltage / 10.0) / 1023.0) * V_REF * TEILER_FAKTOR;
    
    // Der "Stoßdämpfer" (Trägheit für die Anzeige, verhindert starkes Schwanken am Berg)
    if (firstRead) {
      smoothedVoltage = measuredVoltage; // Beim ersten Start sofort den echten Wert nehmen
      firstRead = false;
    } else {
      // 98% alter Wert, 2% neuer Wert -> Die Anzeige sinkt am Berg extrem langsam und stabil!
      smoothedVoltage = (smoothedVoltage * 0.98) + (measuredVoltage * 0.02);
    }
  }

  // Prozentwert aus der gefilterten Spannung berechnen
  int percent = getBatteryPercentage(smoothedVoltage);

  // ---------------------------------------------------------
  // BLOCK 2: LED UPDATE (Alle 50ms für saubere Animationen)
  // ---------------------------------------------------------
  if (currentMillis - previousMillisLED >= 50) {
    previousMillisLED = currentMillis;
    updateLEDs(percent);
    rainbowHue++; 
  }

  // ---------------------------------------------------------
  // BLOCK 3: YAMAHA DATEN SENDEN (Exakt alle 250ms)
  // ---------------------------------------------------------
  if (currentMillis - previousMillisYamaha >= 250) {
    previousMillisYamaha = currentMillis;
    
    data[4] = percent;       // Den gemessenen Prozentwert ins Datenpaket schreiben
    data[18] = chksum();     // Neue Prüfsumme berechnen
    sendData();              // Paket an den Motor feuern!
  }
}

// --- LOGIK: Entladekurve (Angepasst an BMS und echtes Verhalten) ---
int getBatteryPercentage(float v) {
  // Obenrum (100% bis 70%)
  if (v >= 41.2) return 100; 
  if (v >= 40.2) return mapFloat(v, 40.2, 41.2, 90, 100); 
  if (v >= 39.2) return mapFloat(v, 39.2, 40.2, 80, 90);  
  if (v >= 38.3) return mapFloat(v, 38.3, 39.2, 70, 80);  

  // Der flache "Bauch" der Li-Ion Zelle (Hier steckt die meiste Kapazität)
  if (v >= 37.0) return mapFloat(v, 37.0, 38.3, 60, 70); 
  if (v >= 36.0) return mapFloat(v, 36.0, 37.0, 50, 60); // 36.0V = exakt 50%
  if (v >= 35.0) return mapFloat(v, 35.0, 36.0, 40, 50); 
  if (v >= 33.8) return mapFloat(v, 33.8, 35.0, 30, 40); 

  // Untenrum stürzt die Spannung wieder schnell ab (30% bis 0%)
  if (v >= 32.5) return mapFloat(v, 32.5, 33.8, 20, 30);
  if (v >= 31.0) return mapFloat(v, 31.0, 32.5, 10, 20);
  if (v >= 30.0) return mapFloat(v, 30.0, 31.0, 0, 10); 
  
  return 0; // Rückgabe von echtem 0%, keine Hänger am Ende
}

float mapFloat(float x, float in_min, float in_max, float out_min, float out_max) {
  return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

// --- LOGIK: LEDs (In deinen gewünschten exakten 10%-Schritten) ---
void updateLEDs(int percent) {
  FastLED.clear();

  int ledsToLight = 0;
  int colorHue = 0;

  if (percent >= 90) { 
    // 100% - 90%: Regenbogen Welle (schneller gemacht durch * 3)
    fill_rainbow(leds, NUM_LEDS, rainbowHue * 3, 40); 
    FastLED.show();
    return; // Funktion hier beenden, da der Regenbogen schon gezeichnet ist
  } 
  else if (percent >= 80) { 
    // 89% - 80%: 4 LEDs in Grün (Hue 96)
    ledsToLight = 4; colorHue = 96; 
  } 
  else if (percent >= 70) { 
    // 79% - 70%: 4 LEDs in Gelb-Grün (Hue 80)
    ledsToLight = 4; colorHue = 80; 
  } 
  else if (percent >= 60) { 
    // 69% - 60%: 3 LEDs in Gelb-Grün (Hue 80)
    ledsToLight = 3; colorHue = 80; 
  } 
  else if (percent >= 50) { 
    // 59% - 50%: 3 LEDs in Gelb (Hue 64)
    ledsToLight = 3; colorHue = 64; 
  } 
  else if (percent >= 40) { 
    // 49% - 40%: 2 LEDs in Orange (Hue 32)
    ledsToLight = 2; colorHue = 32; 
  } 
  else if (percent >= 30) { 
    // 39% - 30%: 2 LEDs in Rot-Orange (Hue 16)
    ledsToLight = 2; colorHue = 16; 
  } 
  else if (percent >= 20) { 
    // 29% - 20%: 1 LED in Rot-Orange (Hue 16)
    ledsToLight = 1; colorHue = 16; 
  } 
  else if (percent >= 10) { 
    // 19% - 10%: 1 LED in Rot (Hue 0)
    ledsToLight = 1; colorHue = 0; 
  } 
  else { 
    // 9% - 0%: 1 LED blinkend in Rot
    ledsToLight = 1;
    // Durch millis() / 300 blinkt sie etwas schneller (alle 300ms)
    if ((millis() / 300) % 2 == 0) { 
      colorHue = 0; 
    } else {
      ledsToLight = 0; // LED kurz ausschalten für den Blink-Effekt
    }
  }

  // Gewünschte Anzahl LEDs in der berechneten Farbe einschalten
  for (int i = 0; i < ledsToLight; i++) {
    leds[i] = CHSV(colorHue, 255, 255);
  }
  
  FastLED.show(); 
}