#include <Arduino.h>

// USB to UART bridge for STM32F103 using Arduino core
// Connects USB Serial to UART1 (PA9/PA10)
// Uses PC13 LED for activity indication

#define LED_PIN PC13
#define LED_BLINK_DURATION 50      // milliseconds
#define SERIAL_RETRY_INTERVAL 1000 // Try to reconnect every 1 second
#define BUFFER_SIZE 64  // Buffer size for bulk transfers

unsigned long lastLedToggle = 0;
unsigned long lastSerialCheck = 0;
bool ledState = HIGH; // HIGH = LED off for Blue Pill (active low)
bool serialWasConnected = false;

uint8_t buffer[BUFFER_SIZE];  // Shared buffer for Serial transfers

void setup() {
    // Initialize LED
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, HIGH); // LED off initially (active low)

    // Start USB Serial (Non-blocking approach)
    Serial.begin(115200);

    while (!Serial) {
        ledState = !ledState;
        digitalWrite(LED_PIN, ledState);
        delay(500);
    }

    // Start UART1 (PA9 = TX, PA10 = RX)
    Serial1.begin(115200);
}

void restartSerialIfNeeded() {
    // Check USB Serial status every SERIAL_RETRY_INTERVAL ms
    if (millis() - lastSerialCheck >= SERIAL_RETRY_INTERVAL) {
        lastSerialCheck = millis(); // Update check time

        if (!Serial) {
            if (serialWasConnected) {
                Serial.begin(115200); // Try restarting Serial
            }
        } else {
            serialWasConnected = true; // Mark as connected
        }
    }
}

void blinkLed() {
    if (millis() - lastLedToggle >= LED_BLINK_DURATION) {
        ledState = !ledState;
        digitalWrite(LED_PIN, ledState);
        lastLedToggle = millis();
        // Serial.println(millis());
    }
}

void loop() {
    restartSerialIfNeeded();  // Keep checking Serial status in the background

    // USB ECHO, works only with maple board variant in config
    // int ch = Serial.read();
    // if (ch >= 0) {
    //     Serial.write(ch);
    //     blinkLed();
    // }
    // USB → UART1 (Buffered)

    bool activity = false;
    
    int usbBytes = Serial.available();
    if (usbBytes > 0) {
        int bytesRead = Serial.readBytes((char *)buffer, min(usbBytes, BUFFER_SIZE));
        Serial1.write(buffer, bytesRead);
        activity = true;
    }

    // UART1 → USB (Buffered)
    int uartBytes = Serial1.available();
    if (uartBytes > 0) {
        int bytesRead = Serial1.readBytes(buffer, min(uartBytes, BUFFER_SIZE));
        Serial.write(buffer, bytesRead);
        activity = true;
    }

    // LED activity indicator
    if (activity) {
        blinkLed();
    }
}
