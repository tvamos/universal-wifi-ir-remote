#include <Arduino.h>
#include <WiFi.h>
#include <LittleFS.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <LEAmDNS.h>

WebServer server(80);

#define IR_SEND_PIN 22
#define USE_ACTIVE_LOW_OUTPUT_FOR_SEND_PIN
#define NO_LED_FEEDBACK_CODE
#include <IRremote.hpp>

constexpr uint8_t BUTTON_PIN = 17;
constexpr uint32_t YOUTUBE_HOLD_DURATION_MS = 2000;
constexpr uint32_t NEC_REPEAT_INTERVAL_MS = 110;

DNSServer dnsServer;
const char* apSsid = "PicoW-IR-Remote";
const char* apPassword = "12345678";
const char* mdnsHostname = "ir-remote";
const char* credentialsPath = "/wifi.txt";
String savedSsid;
String savedPassword;
bool haveSavedCredentials = false;
bool accessPointActive = false;
bool mdnsActive = false;
uint32_t lastReconnectAttempt = 0;
bool youtubeHoldActive = false;
uint32_t youtubeHoldStartedAt = 0;
uint32_t nextNecRepeatAt = 0;

void stopMDNS() {
    if (mdnsActive) {
        MDNS.end();
        mdnsActive = false;
    }
}

void startMDNS() {
    stopMDNS();
    if (!MDNS.begin(mdnsHostname)) {
        Serial.println("mDNS responder failed to start");
        return;
    }

    if (!MDNS.addService("http", "tcp", 80)) {
        Serial.println("mDNS HTTP service failed to start");
        MDNS.end();
        return;
    }

    mdnsActive = true;
    Serial.print("mDNS: http://");
    Serial.print(mdnsHostname);
    Serial.println(".local/");
}

bool loadCredentials(String& network, String& networkPassword) {
    File file = LittleFS.open(credentialsPath, "r");
    if (!file) return false;

    network = file.readStringUntil('\n');
    networkPassword = file.readStringUntil('\n');
    file.close();
    if (network.endsWith("\r")) network.remove(network.length() - 1);
    if (networkPassword.endsWith("\r"))
        networkPassword.remove(networkPassword.length() - 1);
    return network.length() > 0;
}

bool saveCredentials(const String& network, const String& networkPassword) {
    File file = LittleFS.open(credentialsPath, "w");
    if (!file) return false;

    const bool written = file.println(network) > 0 &&
                         file.println(networkPassword) > 0;
    file.close();
    return written;
}

void printConnectionDetails() {
    Serial.println("Wi-Fi connected");
    Serial.print("SSID: ");
    Serial.println(WiFi.SSID());
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
}

bool connectToNetwork(const String& network, const String& networkPassword,
                      uint32_t timeoutMs) {
    stopMDNS();
    if (accessPointActive) {
        dnsServer.stop();
        // Arduino-Pico provides end() to stop the active network mode.
        WiFi.end();
        accessPointActive = false;
    }

    WiFi.disconnect();
    Serial.print("Connecting to Wi-Fi: ");
    Serial.println(network);
    WiFi.begin(network.c_str(), networkPassword.c_str());

    const uint32_t started = millis();
    while (WiFi.status() != WL_CONNECTED &&
           millis() - started < timeoutMs) {
        delay(250);
    }

    if (WiFi.status() == WL_CONNECTED) {
        lastReconnectAttempt = millis();
        startMDNS();
        printConnectionDetails();
        return true;
    }

    Serial.print("Wi-Fi connection failed: ");
    Serial.println(network);
    WiFi.disconnect();
    return false;
}

void startAccessPoint() {
    WiFi.disconnect();
    if (!WiFi.beginAP(apSsid, apPassword)) {
        Serial.println("SoftAP failed to start");
        return;
    }

    accessPointActive = true;
    dnsServer.start(53, "*", WiFi.softAPIP());
    startMDNS();
    Serial.println("Wi-Fi Access Point started");
    Serial.print("SSID: ");
    Serial.println(apSsid);
    Serial.print("IP: ");
    Serial.println(WiFi.softAPIP());
}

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
    const bool tdc = protocol == "TDC";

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
    } else if (tdc && bits == 18 && (value & 0x20000)) {
        // TDC-38: fixed start bit, followed by D:5, S:5, F:7, MSB first.
    } else return false;

    Serial.printf("IR TX %s %s (%d bits)\n", protocol.c_str(), hex.c_str(), bits);
    digitalWrite(LED_BUILTIN, HIGH);
    if (rc5) {
        uint8_t command = (value & 63) | ((value & 0x1000) ? 0 : 64);
        IrSender.sendRC5((value >> 6) & 31, command, 0, true);
    } else if (rc6) {
        IrSender.sendRC6((value >> 8) & 255, value & 255, 0, true);
    } else if (tdc) {
        uint16_t pulse[99];
        int n = 0;
        bool lastMark = false;
        // TDC bits use 315 us half-bits: 1 is mark/space, 0 is space/mark.
        for (int i = bits - 1; i >= 0; --i) {
            const bool one = (value >> i) & 1;
            for (int half = 0; half < 2; ++half) {
                const bool mark = half == 0 ? one : !one;
                if (n > 0 && mark == lastMark) {
                    pulse[n - 1] += 315;
                } else {
                    pulse[n++] = 315;
                    lastMark = mark;
                }
            }
        }
        IrSender.sendRaw(pulse, n, 38);
        // Preserve the protocol's 89 ms space before a subsequent command.
        delay(89);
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

void sendNecRepeatFrame() {
    uint16_t pulse[] = {9000, 2250, 560};
    digitalWrite(LED_BUILTIN, HIGH);
    IrSender.sendRaw(pulse, 3, 38);
    digitalWrite(LED_BUILTIN, LOW);
}

void processYoutubeHold() {
    if (!youtubeHoldActive) return;

    const uint32_t now = millis();
    if (now - youtubeHoldStartedAt >= YOUTUBE_HOLD_DURATION_MS) {
        youtubeHoldActive = false;
        return;
    }

    if (static_cast<int32_t>(now - nextNecRepeatAt) >= 0) {
        nextNecRepeatAt += NEC_REPEAT_INTERVAL_MS;
        sendNecRepeatFrame();
        if (static_cast<int32_t>(millis() - nextNecRepeatAt) >= 0)
            nextNecRepeatAt = millis() + NEC_REPEAT_INTERVAL_MS;
    }
}


void setup() {
    Serial.begin(115200);

    pinMode(LED_BUILTIN, OUTPUT);
    pinMode(BUTTON_PIN, INPUT_PULLUP);

    IrSender.begin();
    gpio_set_drive_strength(IR_SEND_PIN, GPIO_DRIVE_STRENGTH_12MA);

    Serial.println("Universal WiFi IR Remote on Raspberry Pi Pico W");

    if (!LittleFS.begin()) {
        Serial.println("LittleFS mount failed!");
        return;
    }

    Serial.println("LittleFS mounted");

    haveSavedCredentials = loadCredentials(savedSsid, savedPassword);
    if (haveSavedCredentials) {
        Serial.println("Saved Wi-Fi credentials found");
        if (!connectToNetwork(savedSsid, savedPassword, 15000))
            startAccessPoint();
    } else {
        Serial.println("No saved Wi-Fi credentials");
        startAccessPoint();
    }

    server.on("/", HTTP_GET, []() {
        File file = LittleFS.open("/index.html", "r");

        if (!file) {
            server.send(404, "text/plain", "File not found");
            return;
        }

        server.streamFile(file, "text/html");
        file.close();
    });

    server.on("/wifi", HTTP_POST, []() {
        const String network = server.arg("ssid");
        const String networkPassword = server.arg("password");
        if (network.length() == 0 || network.length() > 32 ||
            networkPassword.length() > 64 ||
            network.indexOf('\n') >= 0 || network.indexOf('\r') >= 0 ||
            networkPassword.indexOf('\n') >= 0 ||
            networkPassword.indexOf('\r') >= 0) {
            server.send(400, "text/plain", "Enter a valid Wi-Fi name and password.");
            return;
        }

        if (!connectToNetwork(network, networkPassword, 15000)) {
            startAccessPoint();
            server.send(400, "text/plain",
                        "Could not connect. The access point is restored; saved credentials are unchanged.");
            return;
        }

        // Update the in-memory credentials only after the LittleFS write succeeds.
        if (!saveCredentials(network, networkPassword)) {
            Serial.println("Connected, but could not save Wi-Fi credentials");
            server.send(500, "text/plain",
                        "Connected, but could not save Wi-Fi credentials.");
            return;
        }

        savedSsid = network;
        savedPassword = networkPassword;
        haveSavedCredentials = true;
        server.send(200, "text/plain", "Connected and credentials saved.");
    });

    server.on("/send", HTTP_POST, []() {
        String bits = server.arg("bits");
        const String protocol = server.arg("protocol");
        const int bitCount = bits.toInt();
        if (bits.length() != 2 || !isDigit(bits[0]) || !isDigit(bits[1])) {
            server.send(400, "text/plain", "Invalid IR parameters");
            return;
        }

        const uint32_t sendStartedAt = millis();
        if (!sendIR(protocol, server.arg("hex"), bitCount)) {
            server.send(400, "text/plain", "Invalid IR parameters");
            return;
        }

        youtubeHoldActive = false;
        if (server.arg("hold") == "1" && protocol == "NEC" && bitCount == 32) {
            youtubeHoldStartedAt = sendStartedAt;
            nextNecRepeatAt = youtubeHoldStartedAt + NEC_REPEAT_INTERVAL_MS;
            youtubeHoldActive = true;
        }
        server.send(200, "text/plain", "OK");
    });

    server.onNotFound([]() {
        if (!accessPointActive) {
            server.send(404, "text/plain", "Not found");
            return;
        }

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

    if (accessPointActive) dnsServer.processNextRequest();
    server.handleClient();
    processYoutubeHold();
    if (mdnsActive) MDNS.update();

    if (!accessPointActive && haveSavedCredentials &&
        WiFi.status() != WL_CONNECTED &&
        millis() - lastReconnectAttempt >= 60000) {
        lastReconnectAttempt = millis();
        Serial.println("Wi-Fi disconnected; retrying saved network");
        connectToNetwork(savedSsid, savedPassword, 15000);
    }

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
