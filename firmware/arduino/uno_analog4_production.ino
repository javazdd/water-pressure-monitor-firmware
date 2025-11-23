#include <Arduino.h>

// Sampling configuration
static const uint32_t SAMPLE_INTERVAL_MS = 1000;   // 1 second
static const uint8_t NUM_SAMPLES_PER_CHANNEL = 8;  // simple averaging per read

// ADC reference voltage (Volts). DEFAULT on Uno is ~5.0 V (Vcc)
static const float ADC_REF_VOLT = 5.000f;

// Channels to read - Tank, House, Prefilter, Postfilter
static const uint8_t ANALOG_PINS[4] = {A0, A1, A2, A3};

static uint32_t lastSampleTimeMs = 0;

static int readAveraged(uint8_t pin, uint8_t numSamples) {
  // Discard first read after channel switch (prevents crosstalk)
  (void) analogRead(pin);
  delayMicroseconds(500);
  
  long acc = 0;
  for (uint8_t i = 0; i < numSamples; i++) {
    acc += analogRead(pin);
    delayMicroseconds(500);  // Increased settling time
  }
  return (int)(acc / numSamples);
}

void setup() {
  analogReference(DEFAULT);

  Serial.begin(115200);
  while (!Serial) { /* wait for serial */ }

  // Warm up reads (first read after channel switch can be a tad off)
  for (uint8_t i = 0; i < 4; i++) {
    (void) analogRead(ANALOG_PINS[i]);
    delay(10);
  }

  lastSampleTimeMs = millis();
  Serial.println(F("Arduino Uno 4-channel analog reader ready"));
  Serial.println(F("A0=Tank, A1=House, A2=Prefilter, A3=Postfilter"));
  Serial.print(F("ADC ref (V): ")); Serial.println(ADC_REF_VOLT, 3);
}

void loop() {
  const uint32_t now = millis();
  if (now - lastSampleTimeMs < SAMPLE_INTERVAL_MS) {
    return;
  }
  lastSampleTimeMs = now;

  int raw[4];
  float volts[4];
  
  // Read each channel with proper settling
  for (uint8_t i = 0; i < 4; i++) {
    raw[i] = readAveraged(ANALOG_PINS[i], NUM_SAMPLES_PER_CHANNEL);
    volts[i] = (raw[i] * ADC_REF_VOLT) / 1023.0f; // 10-bit ADC
    delay(5);  // Extra delay between channels
  }

  // CSV line: time(ms), raw A0..A3, volts 0..3
  // Format: ms,A0,A1,A2,A3,V0,V1,V2,V3
  Serial.print(now);
  Serial.print(',');
  for (uint8_t i = 0; i < 4; i++) {
    Serial.print(raw[i]);
    Serial.print(',');
  }
  for (uint8_t i = 0; i < 4; i++) {
    Serial.print(volts[i], 3);
    if (i < 3) Serial.print(',');
  }
  Serial.println();
}

