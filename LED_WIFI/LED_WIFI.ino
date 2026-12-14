#include <WiFi.h>
#include <WebServer.h>

// Wi-Fi credentials
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// LED configuration
const int LED_PIN = 23;

// Create a web server on port 80
WebServer server(80);

// HTML webpage
const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>ESP32 LED Controller</title>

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
            width: 120px;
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
        <h1>ESP32 LED Controller</h1>

        <p>Control your LED over Wi-Fi.</p>

        <button class="on" onclick="controlLED('on')">
            ON
        </button>

        <button class="off" onclick="controlLED('off')">
            OFF
        </button>

        <p id="status">Checking LED status...</p>
    </div>

    <script>
        async function controlLED(state) {
            const status = document.getElementById("status");

            status.textContent = "Sending command...";

            try {
                const response = await fetch("/" + state);
                const result = await response.text();

                if (!response.ok) {
                    throw new Error(result);
                }

                status.textContent = result;
            } catch (error) {
                status.textContent = "Connection failed. Try again.";
            }
        }
    </script>
</body>
</html>
)rawliteral";

void handleRoot() {
    server.send(200, "text/html", webpage);
}

void handleLEDOn() {
    digitalWrite(LED_PIN, HIGH);
    server.send(200, "text/plain", "LED is ON");
    Serial.println("LED turned ON");
}

void handleLEDOff() {
    digitalWrite(LED_PIN, LOW);
    server.send(200, "text/plain", "LED is OFF");
    Serial.println("LED turned OFF");
}

void setup() {
    Serial.begin(115200);

    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);

    // Connect to Wi-Fi
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);

    Serial.print("Connecting to Wi-Fi");

    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }

    Serial.println();
    Serial.println("Wi-Fi connected!");

    Serial.print("ESP32 IP address: ");
    Serial.println(WiFi.localIP());

    // Configure webpage and control routes
    server.on("/", HTTP_GET, handleRoot);
    server.on("/on", HTTP_GET, handleLEDOn);
    server.on("/off", HTTP_GET, handleLEDOff);

    // Handle unknown routes
    server.onNotFound([]() {
        server.send(404, "text/plain", "Page not found");
    });

    // Start web server
    server.begin();

    Serial.println("Web server started!");
}

void loop() {
    server.handleClient();
}