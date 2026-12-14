#include <WiFi.h>
#include <WebServer.h>

// ==================================================
// 1. WIFI SETTINGS
// ==================================================

const char* WIFI_SSID = "ESP32_bot";
const char* WIFI_PASSWORD = "robot123";

WebServer server(80);

// ==================================================
// 2. MOTOR PINS - L298N
// ==================================================

const uint8_t MOTOR_LEFT_IN1  = 32;
const uint8_t MOTOR_LEFT_IN2  = 33;

const uint8_t MOTOR_RIGHT_IN1 = 23;
const uint8_t MOTOR_RIGHT_IN2 = 22;

// L298N ENA and ENB jumpers must remain installed
// for full-speed operation.

// ==================================================
// 3. ULTRASONIC SENSOR
// ==================================================

const uint8_t TRIG_PIN = 15;
const uint8_t ECHO_PIN = 2;

const float OBSTACLE_DISTANCE_CM = 15.0;

// ==================================================
// 4. SAFETY SETTINGS
// ==================================================

const unsigned long COMMAND_TIMEOUT_MS = 1000;
const unsigned long SENSOR_INTERVAL_MS = 100;

// ==================================================
// 5. ROBOT STATE
// ==================================================

enum RobotCommand {
  CMD_STOP,
  CMD_FORWARD,
  CMD_BACKWARD,
  CMD_LEFT,
  CMD_RIGHT
};

RobotCommand currentCommand = CMD_STOP;

unsigned long lastCommandTime = 0;
unsigned long lastSensorTime = 0;

float distanceCM = -1.0;

bool obstacleDetected = false;
bool sensorReadingValid = false;

// ==================================================
// 6. WEBPAGE
// ==================================================

const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">

<head>
<meta charset="UTF-8">

<meta name="viewport"
content="width=device-width, initial-scale=1, maximum-scale=1">

<title>ESP32 Robot Controller</title>

<style>

* {
  box-sizing: border-box;
}

body {
  font-family: Arial, sans-serif;
  background: #101827;
  color: white;
  text-align: center;
  margin: 0;
  padding: 20px;
  user-select: none;
  -webkit-user-select: none;
}

h1 {
  font-size: 25px;
  margin-bottom: 20px;
}

.status {
  background: #243247;
  padding: 15px;
  border-radius: 14px;
  max-width: 350px;
  margin: auto;
}

.status p {
  margin: 10px 0;
}

#command {
  color: #60a5fa;
}

#obstacle {
  font-weight: bold;
}

.controls {
  display: grid;
  grid-template-columns: repeat(3, 85px);
  gap: 12px;
  justify-content: center;
  margin: 30px auto;
}

button {
  height: 75px;
  width: 85px;
  font-size: 28px;
  border: none;
  border-radius: 16px;
  background: #2563eb;
  color: white;
  cursor: pointer;
  touch-action: none;
  -webkit-tap-highlight-color: transparent;
}

button:active {
  background: #60a5fa;
}

.stop {
  background: #dc2626;
}

.stop:active {
  background: #f87171;
}

.empty {
  visibility: hidden;
}

.note {
  color: #cbd5e1;
  font-size: 14px;
  line-height: 1.6;
}

</style>
</head>

<body>

<h1>ESP32 Robot Controller</h1>

<div class="status">

  <p>
    Command:
    <strong id="command">STOP</strong>
  </p>

  <p>
    Distance:
    <strong id="distance">--</strong> cm
  </p>

  <p id="obstacle">Checking sensor...</p>

  <p id="connection">Connecting...</p>

</div>

<div class="controls">

  <button class="empty" tabindex="-1"> </button>

  <button data-command="forward">▲</button>

  <button class="empty" tabindex="-1"> </button>

  <button data-command="left">◀️</button>

  <button class="stop" data-command="stop">■</button>

  <button data-command="right">▶️</button>

  <button class="empty" tabindex="-1"> </button>

  <button data-command="backward">▼</button>

  <button class="empty" tabindex="-1"> </button>

</div>

<p class="note">
  Hold a direction button to move.<br>
  Release to stop the robot.<br>
  Forward motion stops if the sensor detects an obstacle.
</p>

<script>

const commandLabel = document.getElementById("command");
const distanceLabel = document.getElementById("distance");
const obstacleLabel = document.getElementById("obstacle");
const connectionLabel = document.getElementById("connection");

let activeCommand = "stop";
let commandTimer = null;
let requestInProgress = false;
let requestSequence = 0;

async function sendCommand(command) {

  const sequence = ++requestSequence;

  try {

    const response = await fetch(
      "/cmd?move=" + command,
      { cache: "no-store" }
    );

    if (!response.ok) {
      throw new Error("Command failed");
    }

    if (sequence === requestSequence) {
      connectionLabel.textContent = "Connected";
      commandLabel.textContent = command.toUpperCase();
    }

  } catch (error) {

    connectionLabel.textContent = "Connection lost";

  }
}

function startMove(command) {

  if (command === "stop") {
    stopMove();
    return;
  }

  activeCommand = command;

  sendCommand(command);

  clearInterval(commandTimer);

  commandTimer = setInterval(() => {

    if (activeCommand === command) {
      sendCommand(command);
    }

  }, 300);
}

function stopMove() {

  if (activeCommand === "stop") {
    return;
  }

  activeCommand = "stop";

  clearInterval(commandTimer);
  commandTimer = null;

  sendCommand("stop");
}

document.querySelectorAll("[data-command]").forEach(button => {

  const command = button.dataset.command;

  button.addEventListener("pointerdown", event => {

    event.preventDefault();

    if (command === "stop") {
      stopMove();
    } else {
      startMove(command);
    }

  });

  button.addEventListener("pointerup", event => {

    event.preventDefault();

    if (command !== "stop" && activeCommand === command) {
      stopMove();
    }

  });

  button.addEventListener("pointercancel", () => {
    stopMove();
  });

  button.addEventListener("lostpointercapture", () => {
    if (activeCommand === command) {
      stopMove();
    }
  });

});

document.addEventListener("visibilitychange", () => {

  if (document.hidden) {
    stopMove();
  }

});

window.addEventListener("blur", stopMove);

async function updateStatus() {

  if (requestInProgress) {
    return;
  }

  requestInProgress = true;

  try {

    const response = await fetch(
      "/status",
      { cache: "no-store" }
    );

    if (!response.ok) {
      throw new Error("Status unavailable");
    }

    const data = await response.json();

    distanceLabel.textContent =
      data.distance < 0 ? "No echo" : data.distance.toFixed(1);

    if (!data.valid) {

      obstacleLabel.textContent = "Sensor error";
      obstacleLabel.style.color = "#fbbf24";

    } else if (data.obstacle) {

      obstacleLabel.textContent = "OBSTACLE DETECTED";
      obstacleLabel.style.color = "#f87171";

    } else {

      obstacleLabel.textContent = "Path clear";
      obstacleLabel.style.color = "#4ade80";

    }

    connectionLabel.textContent = "Connected";

  } catch (error) {

    connectionLabel.textContent = "Connection lost";

  } finally {

    requestInProgress = false;

  }
}

setInterval(updateStatus, 500);

updateStatus();

</script>

</body>
</html>
)rawliteral";

// ==================================================
// 7. MOTOR CONTROL
// ==================================================

void stopMotors() {

  digitalWrite(MOTOR_LEFT_IN1, LOW);
  digitalWrite(MOTOR_LEFT_IN2, LOW);

  digitalWrite(MOTOR_RIGHT_IN1, LOW);
  digitalWrite(MOTOR_RIGHT_IN2, LOW);

}

void moveForward() {

  digitalWrite(MOTOR_LEFT_IN1, HIGH);
  digitalWrite(MOTOR_LEFT_IN2, LOW);

  digitalWrite(MOTOR_RIGHT_IN1, HIGH);
  digitalWrite(MOTOR_RIGHT_IN2, LOW);

}

void moveBackward() {

  digitalWrite(MOTOR_LEFT_IN1, LOW);
  digitalWrite(MOTOR_LEFT_IN2, HIGH);

  digitalWrite(MOTOR_RIGHT_IN1, LOW);
  digitalWrite(MOTOR_RIGHT_IN2, HIGH);

}

void turnLeft() {

  // Left motor stopped; right motor moves forward

  digitalWrite(MOTOR_LEFT_IN1, LOW);
  digitalWrite(MOTOR_LEFT_IN2, LOW);

  digitalWrite(MOTOR_RIGHT_IN1, HIGH);
  digitalWrite(MOTOR_RIGHT_IN2, LOW);

}

void turnRight() {

  // Right motor stopped; left motor moves forward

  digitalWrite(MOTOR_LEFT_IN1, HIGH);
  digitalWrite(MOTOR_LEFT_IN2, LOW);

  digitalWrite(MOTOR_RIGHT_IN1, LOW);
  digitalWrite(MOTOR_RIGHT_IN2, LOW);

}

void applyMotorCommand() {

  // Stop if the sensor reading is invalid or
  // an obstacle is detected during forward motion.

  if (currentCommand == CMD_FORWARD) {

    if (!sensorReadingValid || obstacleDetected) {
      stopMotors();
      return;
    }

  }

  switch (currentCommand) {

    case CMD_FORWARD:
      moveForward();
      break;

    case CMD_BACKWARD:
      moveBackward();
      break;

    case CMD_LEFT:
      turnLeft();
      break;

    case CMD_RIGHT:
      turnRight();
      break;

    default:
      stopMotors();
      break;

  }

}

// ==================================================
// 8. ULTRASONIC DISTANCE
// ==================================================

float readDistanceCM() {

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(
    ECHO_PIN,
    HIGH,
    25000UL
  );

  if (duration == 0) {
    return -1.0;
  }

  return duration * 0.0343f / 2.0f;

}

void updateDistanceSensor() {

  unsigned long now = millis();

  if (now - lastSensorTime < SENSOR_INTERVAL_MS) {
    return;
  }

  lastSensorTime = now;

  float reading = readDistanceCM();

  if (reading < 0) {

    distanceCM = -1.0;
    sensorReadingValid = false;
    obstacleDetected = false;

  } else {

    distanceCM = reading;
    sensorReadingValid = true;

    obstacleDetected =
      distanceCM <= OBSTACLE_DISTANCE_CM;

  }

}

// ==================================================
// 9. WEB HANDLERS
// ==================================================

void handleRoot() {

  server.send_P(
    200,
    "text/html",
    webpage
  );

}

void handleCommand() {

  if (!server.hasArg("move")) {

    server.send(
      400,
      "text/plain",
      "Missing movement command"
    );

    return;

  }

  String requested = server.arg("move");

  RobotCommand newCommand;

  if (requested == "forward") {
    newCommand = CMD_FORWARD;
  }
  else if (requested == "backward") {
    newCommand = CMD_BACKWARD;
  }
  else if (requested == "left") {
    newCommand = CMD_LEFT;
  }
  else if (requested == "right") {
    newCommand = CMD_RIGHT;
  }
  else if (requested == "stop") {
    newCommand = CMD_STOP;
  }
  else {

    server.send(
      400,
      "text/plain",
      "Invalid movement command"
    );

    return;

  }

  currentCommand = newCommand;
  lastCommandTime = millis();

  // Apply immediately so stop commands are not delayed
  // until the next loop iteration.

  applyMotorCommand();

  server.send(
    200,
    "text/plain",
    "OK"
  );

}

void handleStatus() {

  String json = "{\"distance\":";

  if (!sensorReadingValid) {
    json += "-1";
  } else {
    json += String(distanceCM, 1);
  }

  json += ",\"obstacle\":";
  json += obstacleDetected ? "true" : "false";

  json += ",\"valid\":";
  json += sensorReadingValid ? "true" : "false";

  json += "}";

  server.send(
    200,
    "application/json",
    json
  );

}

// ==================================================
// 10. SETUP
// ==================================================

void setup() {

  Serial.begin(115200);

  pinMode(MOTOR_LEFT_IN1, OUTPUT);
  pinMode(MOTOR_LEFT_IN2, OUTPUT);

  pinMode(MOTOR_RIGHT_IN1, OUTPUT);
  pinMode(MOTOR_RIGHT_IN2, OUTPUT);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  digitalWrite(TRIG_PIN, LOW);

  stopMotors();

  currentCommand = CMD_STOP;

  // Start Wi-Fi access point

  WiFi.mode(WIFI_AP);

  bool wifiStarted = WiFi.softAP(
    WIFI_SSID,
    WIFI_PASSWORD
  );

  if (!wifiStarted) {

    Serial.println("Wi-Fi AP startup failed");

  } else {

    Serial.println();
    Serial.println("ESP32 Robot Controller Started");

    Serial.print("Wi-Fi Name: ");
    Serial.println(WIFI_SSID);

    Serial.print("Wi-Fi IP: ");
    Serial.println(WiFi.softAPIP());

  }

  server.on("/", HTTP_GET, handleRoot);
  server.on("/cmd", HTTP_GET, handleCommand);
  server.on("/status", HTTP_GET, handleStatus);

  server.begin();

  Serial.println("Web server started");

  lastCommandTime = millis();

  // Obtain an initial distance reading.

  updateDistanceSensor();

}

// ==================================================
// 11. MAIN LOOP
// ==================================================

void loop() {

  server.handleClient();

  updateDistanceSensor();

  // Movement command timeout failsafe.

  if (
    currentCommand != CMD_STOP &&
    millis() - lastCommandTime > COMMAND_TIMEOUT_MS
  ) {

    currentCommand = CMD_STOP;

    stopMotors();

  }

  // Continuously enforce the obstacle safety condition.

  applyMotorCommand();

}