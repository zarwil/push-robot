// Bare-board smoke test for the Nano: no external devices needed.
//  - On-board LED (D13) blinks at 1 Hz.
//  - Prints a heartbeat line over UART (115200 baud) every second.
//  - Echoes back anything you type in the serial monitor (tests RX).
//
// Build/upload:  pio run -e hwtest -t upload
// Monitor:       pio device monitor -e hwtest

#include <Arduino.h>

static uint32_t lastTick = 0;
static uint16_t counter = 0;
static bool ledOn = false;

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  Serial.println(F("\n=== push-robot hwtest: LED + UART ==="));
  Serial.print(F("F_CPU = "));
  Serial.print(F_CPU / 1000000UL);
  Serial.println(F(" MHz"));
  Serial.println(F("Type something - it will be echoed back."));
}

void loop() {
  uint32_t now = millis();
  if (now - lastTick >= 500) {
    lastTick = now;
    ledOn = !ledOn;
    digitalWrite(LED_BUILTIN, ledOn ? HIGH : LOW);
    if (ledOn) {
      Serial.print(F("alive #"));
      Serial.print(counter++);
      Serial.print(F("  uptime "));
      Serial.print(now / 1000UL);
      Serial.println(F(" s"));
    }
  }

  while (Serial.available()) {
    int c = Serial.read();
    Serial.print(F("echo: "));
    Serial.write((uint8_t)c);
    if (c != '\n') Serial.println();
  }
}
