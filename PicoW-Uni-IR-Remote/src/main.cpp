#include <Arduino.h>
#include <WiFi.h>

#define IR_SEND_PIN 22
#define USE_ACTIVE_LOW_OUTPUT_FOR_SEND_PIN
#define NO_LED_FEEDBACK_CODE
#include <IRremote.hpp>

constexpr uint8_t BUTTON_PIN = 17;

void sendPower() {
    Serial.println("Yamaha POWER - NEC 7A-1F");

    digitalWrite(LED_BUILTIN, HIGH);
    IrSender.sendNEC(0x7A, 0x1F, 0);
    digitalWrite(LED_BUILTIN, LOW);
}

void setup() {
    Serial.begin(115200);

    pinMode(LED_BUILTIN, OUTPUT);
    pinMode(BUTTON_PIN, INPUT_PULLUP);

    IrSender.begin();
    gpio_set_drive_strength(IR_SEND_PIN, GPIO_DRIVE_STRENGTH_12MA);

    Serial.println("IR Remote ready");

    WiFi.beginAP("PicoW-IR-Remote", "12345678");

    Serial.print("AP IP address: ");
    Serial.println(WiFi.localIP());
}

void loop() {
    static bool lastReading = HIGH;
    static bool buttonState = HIGH;
    static uint32_t lastChange = 0;

    bool reading = digitalRead(BUTTON_PIN);

    if (reading != lastReading) {
        lastChange = millis();
        lastReading = reading;
    }

    if (millis() - lastChange >= 30) {
        if (reading != buttonState) {
            buttonState = reading;

            if (buttonState == LOW) {
                sendPower();
            }
        }
    }

    if (Serial.available()) {
        char c = Serial.read();

        if (c == 'p' || c == 'P') {
            sendPower();
        }
    }
}