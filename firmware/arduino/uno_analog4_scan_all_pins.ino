#include <Arduino.h>

// SCAN ALL ANALOG PINS - Find where sensors are actually connected

static const float ADC_REF_VOLT = 5.000f;

void setup() {
  analogReference(DEFAULT);
  Serial.begin(115200);
  while (!Serial) { /* wait */ }

  Serial.println(F("================================================="));
  Serial.println(F("SCANNING ALL ANALOG PINS"));
  Serial.println(F("================================================="));
  Serial.println(F(""));
  Serial.println(F("This will show ALL 6 analog pins (A0-A5)"));
  Serial.println(F("Find which ones match your multimeter readings!"));
  Serial.println(F(""));
  Serial.println(F("================================================="));
  Serial.println(F(""));
  delay(2000);
}

void loop() {
  const uint32_t now = millis();
  
  int raw[6];
  float volts[6];
  
  // Read ALL analog pins
  for (uint8_t i = 0; i < 6; i++) {
    // Discard first read
    analogRead(A0 + i);
    delay(10);
    // Take actual reading
    raw[i] = analogRead(A0 + i);
    volts[i] = (raw[i] * ADC_REF_VOLT) / 1023.0f;
  }

  // CSV format: ms,A0_raw,A1_raw,A2_raw,A3_raw,A4_raw,A5_raw,V0,V1,V2,V3,V4,V5
  Serial.print(now);
  for (uint8_t i = 0; i < 6; i++) {
    Serial.print(',');
    Serial.print(raw[i]);
  }
  for (uint8_t i = 0; i < 6; i++) {
    Serial.print(',');
    Serial.print(volts[i], 3);
  }
  Serial.println();

  // Human readable with clear labels
  Serial.println(F("┌─────────────────────────────────────────────────┐"));
  Serial.print(F("│ A0: ")); Serial.print(raw[0]); Serial.print(F(" raw → ")); 
  Serial.print(volts[0], 3); Serial.println(F(" V"));
  
  Serial.print(F("│ A1: ")); Serial.print(raw[1]); Serial.print(F(" raw → ")); 
  Serial.print(volts[1], 3); Serial.println(F(" V"));
  
  Serial.print(F("│ A2: ")); Serial.print(raw[2]); Serial.print(F(" raw → ")); 
  Serial.print(volts[2], 3); Serial.println(F(" V"));
  
  Serial.print(F("│ A3: ")); Serial.print(raw[3]); Serial.print(F(" raw → ")); 
  Serial.print(volts[3], 3); Serial.println(F(" V"));
  
  Serial.print(F("│ A4: ")); Serial.print(raw[4]); Serial.print(F(" raw → ")); 
  Serial.print(volts[4], 3); Serial.println(F(" V"));
  
  Serial.print(F("│ A5: ")); Serial.print(raw[5]); Serial.print(F(" raw → ")); 
  Serial.print(volts[5], 3); Serial.println(F(" V"));
  Serial.println(F("└─────────────────────────────────────────────────┘"));
  
  // Show which pins have real signals (varying significantly)
  int maxVal = max(max(max(raw[0], raw[1]), max(raw[2], raw[3])), max(raw[4], raw[5]));
  int minVal = min(min(min(raw[0], raw[1]), min(raw[2], raw[3])), min(raw[4], raw[5]));
  
  Serial.print(F("Range across all pins: ")); 
  Serial.print(minVal); Serial.print(F(" to ")); Serial.print(maxVal);
  Serial.print(F(" (span = ")); Serial.print(maxVal - minVal); Serial.println(F(")"));
  
  // Identify pins that are varying (likely sensor pins)
  Serial.print(F("Pins with significant signal (>50 count variation): "));
  bool foundAny = false;
  for (uint8_t i = 0; i < 6; i++) {
    if (abs(raw[i] - 286) > 50) {  // Far from the stuck value
      Serial.print(F("A")); Serial.print(i); Serial.print(F(" "));
      foundAny = true;
    }
  }
  if (!foundAny) {
    Serial.println(F("NONE - all stuck near 1.37V!"));
  } else {
    Serial.println();
  }
  
  Serial.println(F(""));
  Serial.println(F(">>> NOW: Use your multimeter on each sensor and"));
  Serial.println(F(">>> find which Arduino pin matches the reading!"));
  Serial.println(F(""));
  Serial.println(F("================================================="));
  Serial.println(F(""));
  
  delay(2000);  // 2 second intervals for easier reading
}

