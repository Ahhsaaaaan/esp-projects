#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

Adafruit_MPU6050 mpu;

// Variables to store our calibration error offsets
float offAx = 0, offAy = 0, offAz = 0;
float offGx = 0, offGy = 0, offGz = 0;

void setup() {
  Serial.begin(115200);
  while (!Serial) delay(10);

  if (!mpu.begin()) {
    Serial.println("MPU6050 not found! Check SDA (21), SCL (22), and 3V3 wiring.");
    while (1) delay(10);
  }

  // Set standard measurement ranges
  mpu.setAccelerometerRange(MPU6050_RANGE_4_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  Serial.println("Keep sensor completely flat and still. Calibrating in 2 seconds...");
  delay(2000);

  // Take 500 samples to find the average resting error
  const int samples = 500;
  float sumAx = 0, sumAy = 0, sumAz = 0;
  float sumGx = 0, sumGy = 0, sumGz = 0;

  for (int i = 0; i < samples; i++) {
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);

    sumAx += a.acceleration.x;
    sumAy += a.acceleration.y;
    sumAz += (a.acceleration.z - 9.81); // Gravity should equal 9.81 m/s^2 when flat
    sumGx += g.gyro.x;
    sumGy += g.gyro.y;
    sumGz += g.gyro.z;
    delay(3);
  }

  offAx = sumAx / samples;
  offAy = sumAy / samples;
  offAz = sumAz / samples;
  offGx = sumGx / samples;
  offGy = sumGy / samples;
  offGz = sumGz / samples;

  Serial.println("Calibration complete!");
}

void loop() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  // Subtract offsets and convert gyro from rad/s to deg/s
  float calAx = a.acceleration.x - offAx;
  float calAy = a.acceleration.y - offAy;
  float calAz = a.acceleration.z - offAz;

  float calGx = (g.gyro.x - offGx) * 57.2958;
  float calGy = (g.gyro.y - offGy) * 57.2958;
  float calGz = (g.gyro.z - offGz) * 57.2958;

  Serial.print("Accel (m/s^2) X:"); Serial.print(calAx, 2);
  Serial.print(" Y:"); Serial.print(calAy, 2);
  Serial.print(" Z:"); Serial.print(calAz, 2);

  Serial.print("  |  Gyro (deg/s) X:"); Serial.print(calGx, 2);
  Serial.print(" Y:"); Serial.print(calGy, 2);
  Serial.print(" Z:"); Serial.println(calGz, 2);

  delay(200);
}
