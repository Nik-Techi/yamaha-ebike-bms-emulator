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

// --- TIMER ---
unsigned long previousMillisLED = 0;
unsigned long previousMillisYamaha = 0;
uint8_t rainbowHue = 0;

void setup() {
  // START YAMAHA KOMMUNIKATION auf Pin TX (Pin 1)
  // 2400 Baud, 8 Data Bits, Even Parity, 1 Stop Bit
  Serial.begin(2400, SERIAL_8E1);
  
  // LEDs STARTEN
  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS).setCorrection(TypicalLEDStrip);
  FastLED.setBrightness(BRIGHTNESS);
  
  // Start-Animation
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

  // Spannung messen und in Prozent umwandeln
  float rawVoltage = 0;
  for(int i=0; i<10; i++) {
    rawVoltage += analogRead(VOLT_PIN);
  }
  rawVoltage = rawVoltage / 10.0;
  
  float voltagePin = (rawVoltage / 1023.0) * V_REF;
  float batteryVoltage = voltagePin * TEILER_FAKTOR;
  int percent = getBatteryPercentage(batteryVoltage);

  // ---------------------------------------------------------
  // BLOCK 1: LED UPDATE (Alle 50ms für Erdbeer-Effekt)
  // ---------------------------------------------------------
  if (currentMillis - previousMillisLED >= 50) {
    previousMillisLED = currentMillis;
    updateLEDs(percent);
    rainbowHue++; 
  }

  // ---------------------------------------------------------
  // BLOCK 2: YAMAHA DATEN SENDEN (Exakt alle 250ms)
  // ---------------------------------------------------------
  if (currentMillis - previousMillisYamaha >= 250) {
    previousMillisYamaha = currentMillis;
    
    data[4] = percent;       // Den gemessenen Prozentwert ins Datenpaket schreiben
    data[18] = chksum();     // Neue Prüfsumme berechnen
    sendData();              // Paket an den Motor feuern!
  }
}

// --- LOGIK: Entladekurve ---
int getBatteryPercentage(float v) {
  if (v >= 41.5) return 100;
  if (v >= 40.0) return mapFloat(v, 40.0, 41.5, 85, 100);
  if (v >= 38.0) return mapFloat(v, 38.0, 40.0, 60, 85);
  if (v >= 36.0) return mapFloat(v, 36.0, 38.0, 30, 60);
  if (v >= 33.0) return mapFloat(v, 33.0, 36.0, 5, 30);
  if (v >= 30.0) return mapFloat(v, 30.0, 33.0, 0, 5);
  return 5; // Minimal 5% senden, damit der Motor nicht im Berg abschaltet!
}

float mapFloat(float x, float in_min, float in_max, float out_min, float out_max) {
  return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

// --- LOGIK: LEDs ---
void updateLEDs(int percent) {
  FastLED.clear();
  if (percent >= 95) {
    fill_rainbow(leds, NUM_LEDS, rainbowHue, 40); 
  } else if (percent >= 75) {
    int hue = map(percent, 75, 94, 64, 96); 
    fill_solid(leds, NUM_LEDS, CHSV(hue, 255, 255));
  } else {
    int ledsToLight = 0;
    int colorHue = 0; 
    if (percent >= 55) { ledsToLight = 3; colorHue = 64; } 
    else if (percent >= 30) { ledsToLight = 2; colorHue = 32; } 
    else if (percent > 0) { ledsToLight = 1; colorHue = 0; }
    else {
      ledsToLight = 1;
      if ((millis() / 500) % 2 == 0) colorHue = 0;
      else ledsToLight = 0; 
    }
    for (int i = 0; i < ledsToLight; i++) {
      leds[i] = CHSV(colorHue, 255, 255);
    }
  }
  FastLED.show(); 
}