#include <Arduino.h>

// USB to UART bridge for STM32F103 using Arduino core
// Connects USB Serial to UART1 (PA9/PA10)
// Uses PC13 LED for activity indication

#define LED_PIN PC13
#define LED_BLINK_DURATION 50  // milliseconds

unsigned long lastLedToggle = 0;
bool ledState = HIGH;  // HIGH is LED off for Blue Pill (active low)

void setup() {
  // Initialize USB serial port (Virtual COM port)
  Serial.begin(115200);
  
  // Initialize UART1
  // PA9 is TX, PA10 is RX
  Serial1.begin(115200);
  
  // Initialize LED pin
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);  // Turn LED off initially (active low)
  
  // Optional: Wait for USB Serial to be ready
  while (!Serial) {
    delay(10);
  }
}

void blinkLed() {
  if (millis() - lastLedToggle >= LED_BLINK_DURATION) {
    ledState = !ledState;
    digitalWrite(LED_PIN, ledState);
    lastLedToggle = millis();
  }
}

void loop() {
  bool activity = false;
  
  // Forward data from USB to UART1
  if (Serial.available()) {
    Serial1.write(Serial.read());
    activity = true;
  }
  
  // Forward data from UART1 to USB
  if (Serial1.available()) {
    Serial.write(Serial1.read());
    activity = true;
  }
  
  // Blink LED on data activity
  if (activity) {
    digitalWrite(LED_PIN, LOW);  // Turn LED on
    lastLedToggle = millis();
  } else if (millis() - lastLedToggle >= LED_BLINK_DURATION) {
    digitalWrite(LED_PIN, HIGH);  // Turn LED off after duration
  }
}