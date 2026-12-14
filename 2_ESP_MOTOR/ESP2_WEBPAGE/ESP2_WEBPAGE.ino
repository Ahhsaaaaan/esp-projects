#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>

// Robot ESP32 hotspot credentials
const char* ssid = "ESP32_Motor";
const char* password = "Robot12345";

// Robot ESP32 address
const char* robotIP = "192.168.4.1";

// Remote ESP32 webpage address
IPAddress localIP(192, 168, 4, 10);
IPAddress gateway(192, 168, 4, 1);
IPAddress subnet(255, 255, 255, 0);

// Web server for the remote controller
WebServer server(80);

// Webpage
const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>Wireless Robot Controller</title>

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
            font-size: 18px;
        }
    </style>
</head>

<body>
    <div class="container">
        <h1>Wireless Robot Controller</h1>
        <p>Two-ESP32 motor control system</p>

        <button class="on" onclick="controlMotor('on')">
            MOTOR ON
        </button>

        <button class="off" onclick="controlMotor('off')">
            MOTOR OFF
        </button>

        <p id="status">Ready</p>
    </div>

    <script>
        async function controlMotor(action) {
            const status = document.getElementById("status");
            status.textContent = "Sending command...";

            try {
                const response = await fetch("/control/" + action);
                const result = await response.text();

                if (!response.ok) {
                    throw new Error(result);
                }

                status.textContent = result;
            } catch (error) {
                status.textContent = "Command failed!";
            }
        }
    </script>
</body>
</html>
)rawliteral";

// Serve the webpage
void handleRoot() {
    server.send(200, "text/html", webpage);
}

// Send a motor command to ESP32 #1
void sendMotorCommand(String action) {
    if (WiFi.status() != WL_CONNECTED) {
        server.send(503, "text/plain", "Robot Wi-Fi disconnected");
        return;
    }

    HTTPClient http;

    String url = String("http://") + robotIP +
                 "/motor/" + action;

    http.setTimeout(2000);
    http.begin(url);

    int httpCode = http.GET();

    if (httpCode == 200) {
        String response = http.getString();
        server.send(200, "text/plain", response);

        Serial.print("Robot response: ");
        Serial.println(response);
    } else {
        server.send(502, "text/plain", "Robot did not respond");

        Serial.print("HTTP error: ");
        Serial.println(httpCode);
    }

    http.end();
}

void handleMotorOn() {
    sendMotorCommand("on");
}

void handleMotorOff() {
    sendMotorCommand("off");
}

void setup() {
    Serial.begin(115200);

    // Connect to the robot's Wi-Fi hotspot
    WiFi.mode(WIFI_STA);

    // Configure the remote board's static IP
    if (!WiFi.config(localIP, gateway, subnet)) {
        Serial.println("Static IP configuration failed");
    }

    WiFi.begin(ssid, password);

    Serial.print("Connecting to robot hotspot");

    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");

        // Don't wait forever if the hotspot is unavailable
        static unsigned long startTime = millis();

        if (millis() - startTime > 20000) {
            Serial.println("\nWi-Fi connection timed out. Restarting...");
            ESP.restart();
        }
    }

    Serial.println("\nConnected to robot hotspot!");

    Serial.print("Remote ESP32 IP: ");
    Serial.println(WiFi.localIP());

    // Configure webpage and command routes
    server.on("/", HTTP_GET, handleRoot);
    server.on("/control/on", HTTP_GET, handleMotorOn);
    server.on("/control/off", HTTP_GET, handleMotorOff);

    server.onNotFound([]() {
        server.send(404, "text/plain", "Page not found");
    });

    server.begin();

    Serial.println("Remote web server started!");
    Serial.println("Open http://192.168.4.10 on your Mac");
}

void loop() {
    server.handleClient();
}