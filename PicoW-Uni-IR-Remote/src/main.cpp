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

// Input: full frame, in transmission order, most significant bit first.
// RC5 includes start/field, RC6 excludes start. Toggle is automatic.
bool sendIR(const String& protocol, const String& hex, int bits) {
    if (hex.length() == 0 || hex.length() > 12 || bits < 1 || bits > 48)
        return false;
    for (size_t i = 0; i < hex.length(); ++i) {
        char c = hex[i];
        if (!isxdigit((unsigned char)c)) return false;
    }
    uint64_t value = strtoull(hex.c_str(), nullptr, 16);
    if (value >> bits) return false;

    const bool nec = protocol == "NEC" || protocol == "NEC2";
    const bool sony = protocol == "Sony SIRC";
    const bool rc5 = protocol == "RC5";
    const bool rc6 = protocol == "RC6";

    // Carrier (kHz), header mark/space, bit mark, zero/one spaces (us).
    struct Timing {
        uint8_t khz;
        uint16_t header, gap, mark, zero, one;
    };
    Timing t{};
    if (nec && bits == 32)
        t = {38, 9000, 4500, 560, 560, 1690};
    else if (protocol == "Samsung" && bits == 32)
        t = {38, 4500, 4500, 560, 560, 1690};
    else if (protocol == "Panasonic Kaseikyo" && bits == 48)
        t = {37, 3456, 1728, 432, 432, 1296};
    else if (protocol == "JVC" && bits == 16)
        t = {38, 8400, 4200, 525, 525, 1575};
    else if (protocol == "LG" && bits == 28)
        t = {38, 9000, 4200, 500, 550, 1580};
    else if (sony && (bits == 12 || bits == 15 || bits == 20))
        t = {40, 2400, 600, 0, 0, 0};
    else if (rc5 && bits == 14 && (value & 0x2000)) {
        // Manchester encoding handled by IRremote.
    } else if (rc6 && bits == 20 && (value >> 17) == 0) {
        // RC6 mode 0 only.
    } else return false;

    Serial.printf("IR TX %s %s (%d bits)\n", protocol.c_str(), hex.c_str(), bits);
    digitalWrite(LED_BUILTIN, HIGH);
    if (rc5) {
        uint8_t command = (value & 63) | ((value & 0x1000) ? 0 : 64);
        IrSender.sendRC5((value >> 6) & 31, command, 0, true);
    } else if (rc6) {
        IrSender.sendRC6((value >> 8) & 255, value & 255, 0, true);
    } else {
        uint16_t pulse[99];
        int n = 0;
        pulse[n++] = t.header;
        pulse[n++] = t.gap;
        for (int i = bits - 1; i >= 0; --i) {
            bool one = (value >> i) & 1;
            if (sony) {
                pulse[n++] = one ? 1200 : 600;
                if (i > 0) pulse[n++] = 600;
            } else {
                pulse[n++] = t.mark;
                pulse[n++] = one ? t.one : t.zero;
            }
        }
        if (!sony) pulse[n++] = t.mark;
        for (int frame = 0; frame < (sony ? 3 : 1); ++frame) {
            uint32_t start = micros();
            IrSender.sendRaw(pulse, n, t.khz);
            if (sony && frame < 2) {
                while (micros() - start < 45000UL) yield();
            }
        }
    }
    digitalWrite(LED_BUILTIN, LOW);
    return true;
}


void setup() {
    Serial.begin(115200);

    pinMode(LED_BUILTIN, OUTPUT);
    pinMode(BUTTON_PIN, INPUT_PULLUP);

    IrSender.begin();
    gpio_set_drive_strength(IR_SEND_PIN, GPIO_DRIVE_STRENGTH_12MA);

    Serial.println("Universal WiFi IR Remote on Raspberry Pi Pico W");

    WiFi.beginAP(ssid, password);
    dnsServer.start(53, "*", WiFi.softAPIP());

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

    server.on("/send", HTTP_POST, []() {
        String bits = server.arg("bits");
        if (bits.length() == 2 && isDigit(bits[0]) && isDigit(bits[1]) &&
            sendIR(server.arg("protocol"), server.arg("hex"), bits.toInt())) {
            server.send(200, "text/plain", "OK");
        } else {
            server.send(400, "text/plain", "Invalid IR parameters");
        }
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
                sendIR("NEC", "5EA1F807", 32);
            }
        }
    }

    if (Serial.available()) {
        char c = Serial.read();

        if (c == 'p' || c == 'P') {
            sendIR("NEC", "5EA1F807", 32);
        }
    }
}
