#include <Arduino.h>
#include <WiFi.h>
#include <LittleFS.h>
#include <WebServer.h>
#include <DNSServer.h>

WebServer server(80);

#define IR_SEND_PIN 22
#define USE_ACTIVE_LOW_OUTPUT_FOR_SEND_PIN
#define NO_LED_FEEDBACK_CODE
#include <IRremote.hpp>

constexpr uint8_t BUTTON_PIN = 17;

DNSServer dnsServer;
const char* ssid = "PicoW-IR-Remote";
const char* password = "12345678";

void sendPower() {
    Serial.println("Yamaha POWER - NEC 7A-1F");

    digitalWrite(LED_BUILTIN, HIGH);
    IrSender.sendNEC(0x7A, 0x1F, 0);
    digitalWrite(LED_BUILTIN, LOW);
}

void setup() {

    pinMode(LED_BUILTIN, OUTPUT);
    pinMode(BUTTON_PIN, INPUT_PULLUP);

    Serial.begin(115200);

    digitalWrite(LED_BUILTIN, HIGH);
    delay (5000);
    digitalWrite(LED_BUILTIN, LOW);

    IrSender.begin();
    gpio_set_drive_strength(IR_SEND_PIN, GPIO_DRIVE_STRENGTH_12MA);

    Serial.println();
    Serial.println("================================================");
    Serial.println(" Universal WiFi IR Remote on Raspberry PI Pico W");
    Serial.println("================================================");

    WiFi.beginAP(ssid, password);
    dnsServer.start(53, "*", WiFi.softAPIP() );

    Serial.println();
    Serial.println("==============================");
    Serial.println(" WiFi Access Point");
    Serial.println("==============================");
    Serial.print("SSID:     ");
    Serial.println(ssid);
    Serial.print("Password: ");
    Serial.println(password);
    Serial.print("IP:       ");
    Serial.println(WiFi.softAPIP());
    Serial.println("==============================");

    if (!LittleFS.begin()) {
        Serial.println("LittleFS mount failed!");
        return;
    }

    Serial.println("LittleFS mounted");

    server.on("/", HTTP_GET, []() {
        File file = LittleFS.open("/index.html", "r");

        if (!file) {
            server.send(404, "text/plain", "File not found");
            return;
        }

    server.streamFile(file, "text/html");
    file.close();
});

server.on("/power", HTTP_POST, []() {
    sendPower();
    server.send(200, "text/plain", "OK");
});

server.onNotFound([]() {
    Serial.print("Host: ");
    Serial.println(server.hostHeader());
    Serial.print("URI:  ");
    Serial.println(server.uri());

    server.sendHeader("Location", "http://192.168.4.1/");
    server.send(302, "text/plain", "");
});

server.begin();
Serial.println("Web server started");

}

void loop() {
    static bool lastReading = HIGH;
    static bool buttonState = HIGH;
    static uint32_t lastChange = 0;

    bool reading = digitalRead(BUTTON_PIN);

    dnsServer.processNextRequest();
    server.handleClient();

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