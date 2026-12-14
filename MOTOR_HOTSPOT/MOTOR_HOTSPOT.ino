#include <WiFi.h>
#include <WebServer.h>

// ESP32 hotspot credentials
const char* ssid = "ESP32_Motor";
const char* password = "Robot12345";

// L298N motor control pins
const int IN1 = 22;
const int IN2 = 23;

// Web server
WebServer server(80);

// HTML webpage
const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>ESP32 Motor Controller</title>

    <style>
        body {
            font-family: Arial, sans-serif;
            text-align: center;
            background: #111827;
            color: white;
            padding: 40px 15px;
        }

        .container {
            max-width: 400px;
            margin: auto;
            padding: 30px 20px;
            background: #1f2937;
            border-radius: 20px;
        }

        h1 {
            color: #60a5fa;
        }

        button {
            width: 130px;
            padding: 15px;
            margin: 10px;
            border: none;
            border-radius: 10px;
            font-size: 18px;
            font-weight: bold;
            cursor: pointer;
            color: white;
        }

        .on {
            background: #16a34a;
        }

        .off {
            background: #dc2626;
        }

        #status {
            margin-top: 25px;
            font-size: 20px;
        }
    </style>
</head>

<body>
    <div class="container">
        <h1>ESP32 Motor Controller</h1>
        <p>Control your BO motor over Wi-Fi.</p>

        <button class="on" onclick="controlMotor('on')">
            MOTOR ON
        </button>

        <button class="off" onclick="controlMotor('off')">
            MOTOR OFF
        </button>

        <p id="status">Motor status: Unknown</p>
    </div>

    <script>
        async function controlMotor(action) {
            const status = document.getElementById("status");
            status.textContent = "Sending command...";

            try {
                const response = await fetch("/motor/" + action);
                const result = await response.text();

                if (!response.ok) {
                    throw new Error(result);
                }

                status.textContent = result;
            } catch (error) {
                status.textContent = "Connection failed!";
            }
        }
    </script>
</body>
</html>
)rawliteral";

// Display webpage
void handleRoot() {
    server.send(200, "text/html", webpage);
}

// Turn motor on
void handleMotorOn() {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);

    server.send(200, "text/plain", "Motor is ON");
    Serial.println("Motor ON");
}

// Turn motor off
void handleMotorOff() {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);

    server.send(200, "text/plain", "Motor is OFF");
    Serial.println("Motor OFF");
}

void setup() {
    Serial.begin(115200);

    // Configure motor pins
    pinMode(IN1, OUTPUT);
    pinMode(IN2, OUTPUT);

    // Keep motor off during startup
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);

    // Start ESP32 Wi-Fi hotspot
    WiFi.mode(WIFI_AP);

    bool hotspotStarted = WiFi.softAP(ssid, password);

    if (hotspotStarted) {
        Serial.println("ESP32 hotspot started!");
        Serial.print("Wi-Fi name: ");
        Serial.println(ssid);

        Serial.print("IP address: ");
        Serial.println(WiFi.softAPIP());
    } else {
        Serial.println("Failed to start hotspot!");
    }

    // Configure web server routes
    server.on("/", HTTP_GET, handleRoot);
    server.on("/motor/on", HTTP_GET, handleMotorOn);
    server.on("/motor/off", HTTP_GET, handleMotorOff);

    server.onNotFound([]() {
        server.send(404, "text/plain", "Page not found");
    });

    // Start server
    server.begin();

    Serial.println("Motor web server started!");
}

void loop() {
    server.handleClient();
}