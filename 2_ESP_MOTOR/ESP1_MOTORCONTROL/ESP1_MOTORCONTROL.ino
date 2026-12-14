#include <WiFi.h>
#include <WebServer.h>

// Wi-Fi hotspot credentials
const char* ssid = "ESP32_Motor";
const char* password = "Robot12345";

// L298N pins
const int IN1 = 22;
const int IN2 = 23;

// Web server for receiving commands
WebServer server(80);

void handleMotorOn() {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);

    server.send(200, "text/plain", "Motor is ON");
    Serial.println("Remote command: MOTOR ON");
}

void handleMotorOff() {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);

    server.send(200, "text/plain", "Motor is OFF");
    Serial.println("Remote command: MOTOR OFF");
}

void setup() {
    Serial.begin(115200);

    pinMode(IN1, OUTPUT);
    pinMode(IN2, OUTPUT);

    // Keep motor off at startup
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);

    // Start Wi-Fi access point
    WiFi.mode(WIFI_AP);

    if (WiFi.softAP(ssid, password)) {
        Serial.println("Robot hotspot started!");
        Serial.print("SSID: ");
        Serial.println(ssid);
        Serial.print("Robot IP: ");
        Serial.println(WiFi.softAPIP());
    } else {
        Serial.println("Hotspot failed to start!");
    }

    // Receive commands from remote ESP32
    server.on("/motor/on", HTTP_GET, handleMotorOn);
    server.on("/motor/off", HTTP_GET, handleMotorOff);

    server.onNotFound([]() {
        server.send(404, "text/plain", "Unknown command");
    });

    server.begin();

    Serial.println("Robot command server started!");
}

void loop() {
    server.handleClient();
}