# ESP32 Learning Projects

ESP32 sketches built while learning Wi-Fi web servers, multi-board HTTP control, motor actuation, and IMU calibration.

## Projects

- **`ROBOT_CAR/`** — Wi-Fi AP web-controlled robot car with live ultrasonic distance telemetry, command timeout failsafe, and obstacle auto-stop.
- **`2_ESP_MOTOR/`** — Two-ESP32 wireless bridge (`ESP2_WEBPAGE` serves the UI and forwards HTTP commands to `ESP1_MOTORCONTROL`).
- **`MOTOR_HOTSPOT/`** — ESP32 SoftAP web server controlling a BO motor via L298N.
- **`MOTOR_WIFI/`** — Wi-Fi STA web server controlling a BO motor *(update Wi-Fi credentials before flashing)*.
- **`LED_WIFI/`** — Wi-Fi STA web server controlling an LED *(update Wi-Fi credentials before flashing)*.
- **`MPU_CALIBRATION/`** — MPU6050 6-axis resting offset calibration utility.
