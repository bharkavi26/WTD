/**************************************************************
   Blynk + ESP32 + HX711 + MPU6050 + Reed Switch + LCD
**************************************************************/

#define BLYNK_TEMPLATE_ID   "TMPL3SWV8Ks63"
#define BLYNK_TEMPLATE_NAME "WeightScale"
#define BLYNK_AUTH_TOKEN    "pJrn10M52kMcsl48pR-0h7a8kgBSH6a5"

// -------------------- Libraries --------------------
#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>

#include <HX711.h>
#include <LiquidCrystal.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

// -------------------- WiFi Credentials --------------------
char auth[] = BLYNK_AUTH_TOKEN;
char ssid[] = "Galaxy M36 5G B78C";       // 🔹 Replace with your Wi-Fi SSID
char pass[] = "12345678";   // 🔹 Replace with your Wi-Fi Password

// -------------------- Pin Definitions --------------------
#define DOUT 32       // HX711 Data pin
#define CLK  33       // HX711 Clock pin
#define SENSOR_PIN 23 // Reed switch / Hall sensor

#define VPIN_WEIGHT V0
#define VPIN_TAMPER V1

// LCD connections (RS, E, D4, D5, D6, D7)
LiquidCrystal lcd(16, 17, 18, 19, 25, 26);

HX711 scale;
Adafruit_MPU6050 mpu;

// -------------------- Calibration --------------------
float calibration_factor = -209.70; // Adjust after calibration

// -------------------- Variables --------------------
float weight = 0;
int sensorState = HIGH;
String tamperStatus = "Normal";

// Tamper detection threshold
const float SHAKE_THRESHOLD = 3.0; // m/s^2, tune as needed

// -------------------- Setup --------------------
void setup() {
  Serial.begin(115200);

  // LCD Init
  lcd.begin(16, 2);
  lcd.print("Weight System");
  delay(2000);
  lcd.clear();

  // HX711 Init
  scale.begin(DOUT, CLK);
  scale.set_scale(calibration_factor);
  scale.tare(); // Reset the scale to 0
  delay(2000);

  // Reed Switch Init
  pinMode(SENSOR_PIN, INPUT_PULLUP);

  // MPU6050 Init
  Wire.begin(21, 22); // SDA = 21, SCL = 22
  if (!mpu.begin()) {
    Serial.println("MPU6050 not found!");
    lcd.setCursor(0, 1);
    lcd.print("MPU6050 Error");
    while (1) delay(10);
  }
  Serial.println("MPU6050 connected!");
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  // WiFi + Blynk connection
  Blynk.begin(auth, ssid, pass);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("WiFi Connected!");

  lcd.print("Ready...");
  delay(1000);
  lcd.clear();
}

// -------------------- Loop --------------------
void loop() {
  Blynk.run();

  // -------------------- Read Weight --------------------
  if (scale.is_ready()) {
    static float weightSum = 0;
    static int count = 0;

    float currentWeight = scale.get_units(1); // single reading
    weightSum += currentWeight;
    count++;

    if (count >= 5) { // average of last 5 readings
        weight = weightSum / count;
        weightSum = 0;
        count = 0;

        weight = weight / 1000.0; // convert to kg

        Serial.print("Weight: ");
        Serial.print(weight, 3);
        Serial.println(" kg");

        lcd.setCursor(0, 0);
        lcd.print("Weight: ");
        lcd.print(weight, 3);
        lcd.print("kg   "); //clear tare

    }
}

  // -------------------- Reed + MPU Tamper --------------------
  sensorState = digitalRead(SENSOR_PIN);

  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  float accelMag = sqrt(a.acceleration.x * a.acceleration.x +
                        a.acceleration.y * a.acceleration.y +
                        a.acceleration.z * a.acceleration.z);

  bool shakeDetected = abs(accelMag - 9.8) > SHAKE_THRESHOLD;

  lcd.setCursor(0, 1);
  if (sensorState == LOW) {
    tamperStatus = "⚠ Reed";
    lcd.print("Tamper: Reed    ");
    Serial.println("Tamper Detected! (Reed)");
  } else if (shakeDetected) {
    tamperStatus = "⚠ Shake";
    lcd.print("Tamper: Shake   ");
    Serial.println("Tamper Detected! (Shake)");
  } else {
    tamperStatus = "✅ Normal";
    lcd.print("Normal          ");
    Serial.println("Normal");
  }

  // ----- Send to Blynk -----
  Blynk.virtualWrite(VPIN_WEIGHT, weight); // send weight

  static String lastStatus = ""; // tamper protection
  if (tamperStatus != lastStatus) {
    Blynk.virtualWrite(VPIN_TAMPER, tamperStatus);
    if (tamperStatus != "✅ Normal") {
      Blynk.logEvent("tamper_alert", tamperStatus);
    }
    lastStatus = tamperStatus;
  }

  delay(500);


