/*
 * IoT-Based Photobioreactor — firmware
 * ESP32 closed-loop control + dual-cloud telemetry for microalgae CO2
 * sequestration.
 *
 * Provenance: reconstructed from Appendix A of the author's final-year
 * project report "IoT-Based Photobioreactor" (Universiti Kuala Lumpur,
 * Malaysian Institute of Information Technology, March 2025).
 *
 * Credentials are placeholders on purpose: fill them in locally and never
 * commit real values (.gitignore guards secrets.h / credentials.h).
 */

#define BLYNK_TEMPLATE_ID   ""
#define BLYNK_TEMPLATE_NAME ""
#define BLYNK_AUTH_TOKEN    ""

#include <DHT.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <BlynkSimpleEsp32.h>

// ── Pin definitions ──────────────────────────────────────────────────────
#define LDR_PIN    32   // LDR module, digital out (HIGH = dark)
#define MQ135_PIN  35   // MQ-135 gas sensor, analog out
#define FAN_PIN    26   // DC fan (aeration) via driver
#define LED_PIN1   12   // white grow LEDs x4
#define LED_PIN2   13
#define LED_PIN3   25
#define LED_PIN4   23
#define DHT_PIN    14   // DHT22

// ── Constants ────────────────────────────────────────────────────────────
#define DHT_TYPE      DHT22
#define CO2_THRESHOLD 500     // ppm — fan aeration setpoint
#define LOG_INTERVAL  5000    // ms — serial + Sheets logging cadence

// ── MQ-135 calibration (R0 from clean-air burn-in) ───────────────────────
#define R0      1185.54
#define RL      22.0
#define ADC_MAX 4095.0
#define VCC     5

DHT dht(DHT_PIN, DHT_TYPE);

// ── Wi-Fi credentials (placeholders — fill locally, do not commit) ───────
const char* ssid             = "";
const char* password         = "";
const char* googleScriptURL  = "";  // Google Apps Script webhook URL

// ── Blynk virtual pins ───────────────────────────────────────────────────
#define VPIN_LIGHT_STATE V0  // light ON/OFF status
#define VPIN_CO2         V1  // CO2 ppm value
#define VPIN_FAN_STATE   V2  // fan ON/OFF status
#define VPIN_TEMP        V3  // temperature
#define VPIN_HUMIDITY    V4  // humidity
#define VPIN_LDR         V5  // LDR dark/light state

void controlLights(bool isDark);
void sendToGoogleSheet(bool isDark, float co2, float temp, float humidity,
                       String lights, String fan);
float readCO2();
void controlFan(float co2ppm);
void notifyFanLightStatus();

void setup() {
  Serial.begin(115200);
  delay(2000);

  pinMode(LDR_PIN, INPUT);
  pinMode(MQ135_PIN, INPUT);
  pinMode(FAN_PIN, OUTPUT);
  pinMode(LED_PIN1, OUTPUT);
  pinMode(LED_PIN2, OUTPUT);
  pinMode(LED_PIN3, OUTPUT);
  pinMode(LED_PIN4, OUTPUT);

  dht.begin();

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected!");

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, password);
  Serial.println("Blynk Connected!");

  Serial.println("Time(ms),Dark,CO2(ppm),Temp(C),Humidity(%),Lights,Fan");
}

void loop() {
  Blynk.run();

  static unsigned long lastLogTime = 0;
  static unsigned long lastSendTime = 0;

  // Read sensors
  bool isDark = digitalRead(LDR_PIN) == HIGH;
  float temp = dht.readTemperature();
  float humidity = dht.readHumidity();
  float co2ppm = readCO2();

  // Threshold control
  controlLights(isDark);
  controlFan(co2ppm);
  notifyFanLightStatus();

  // Push live state to Blynk
  Blynk.virtualWrite(VPIN_LIGHT_STATE, digitalRead(LED_PIN1) ? 1 : 0);
  Blynk.virtualWrite(VPIN_CO2, co2ppm);
  Blynk.virtualWrite(VPIN_TEMP, temp);
  Blynk.virtualWrite(VPIN_HUMIDITY, humidity);
  Blynk.virtualWrite(VPIN_FAN_STATE, digitalRead(FAN_PIN) ? 1 : 0);
  Blynk.virtualWrite(VPIN_LDR, isDark ? 1 : 0);

  // CSV log to serial
  if (millis() - lastLogTime >= LOG_INTERVAL) {
    Serial.print(millis()); Serial.print(",");
    Serial.print(isDark ? "YES" : "NO"); Serial.print(",");
    Serial.print(co2ppm); Serial.print(",");
    Serial.print(isnan(temp) ? -999 : temp); Serial.print(",");
    Serial.print(isnan(humidity) ? -999 : humidity); Serial.print(",");
    Serial.print(digitalRead(LED_PIN1) ? "ON" : "OFF"); Serial.print(",");
    Serial.println(digitalRead(FAN_PIN) ? "ON" : "OFF");
    lastLogTime = millis();
  }

  // Append to Google Sheets via Apps Script webhook
  if (WiFi.status() == WL_CONNECTED && millis() - lastSendTime >= LOG_INTERVAL) {
    lastSendTime = millis();
    sendToGoogleSheet(isDark, co2ppm, temp, humidity,
                      digitalRead(LED_PIN1) ? "ON" : "OFF",
                      digitalRead(FAN_PIN) ? "ON" : "OFF");
  } else if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi Disconnected - Attempting to reconnect");
    WiFi.reconnect();
    delay(2000);
  }

  delay(150);
}

void sendToGoogleSheet(bool isDark, float co2, float temp, float humidity,
                       String lights, String fan) {
  WiFiClientSecure *client = new WiFiClientSecure;
  HTTPClient http;

  // Bypass SSL verification (needed for the Apps Script redirect chain)
  client->setInsecure();

  String url = String(googleScriptURL) +
               "?light=" + String(isDark ? 1 : 0) +
               "&co2=" + String(co2) +
               "&temp=" + String(temp) +
               "&humidity=" + String(humidity) +
               "&lights=" + lights +
               "&fan=" + fan;

  Serial.println("Sending to: " + url);

  http.begin(*client, url);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);  // must follow redirects

  int httpCode = http.GET();
  if (httpCode > 0) {
    Serial.printf("HTTP response code: %d\n", httpCode);
    if (httpCode == HTTP_CODE_OK) {
      String payload = http.getString();
      Serial.println("Response: " + payload);
    }
  } else {
    Serial.printf("HTTP error: %s\n", http.errorToString(httpCode).c_str());
  }

  http.end();
  delete client;
}

float readCO2() {
  int rawValue = analogRead(MQ135_PIN);
  float voltage = rawValue * (VCC / ADC_MAX);
  float Rs = (VCC - voltage) / voltage * RL;
  float ratio = Rs / R0;

  // Standard MQ-135 CO2 approximation curve
  float ppm = 116.602068 * pow(ratio, -2.769034857);

  // Temperature compensation (2 % per degC off 25 degC)
  float temp = dht.readTemperature();
  if (!isnan(temp)) {
    ppm *= 1.0 + (0.02 * (temp - 25.0));
  }

  return ppm;
}

void controlLights(bool isDark) {
  // Photoperiod: grow LEDs on when the chamber reads dark
  digitalWrite(LED_PIN1, isDark ? HIGH : LOW);
  digitalWrite(LED_PIN2, isDark ? HIGH : LOW);
  digitalWrite(LED_PIN3, isDark ? HIGH : LOW);
  digitalWrite(LED_PIN4, isDark ? HIGH : LOW);
}

void controlFan(float co2ppm) {
  // Aeration setpoint: fan runs above the CO2 threshold
  digitalWrite(FAN_PIN, co2ppm > CO2_THRESHOLD ? HIGH : LOW);
}

void notifyFanLightStatus() {
  static bool lastFanState = false;
  static bool lastLightState = false;
  static unsigned long lastNotificationTime = 0;

  bool fanOn = digitalRead(FAN_PIN);
  bool lightsOn = digitalRead(LED_PIN1);

  // Check at most every 2 s to avoid event spam
  if (millis() - lastNotificationTime < 2000) {
    return;
  }

  if (fanOn != lastFanState) {
    String message = fanOn
        ? "Fan Activated (CO2: " + String(readCO2()) + " ppm)"
        : "Fan Deactivated";
    if (Blynk.connected()) {
      Blynk.logEvent("fan_state_change", message);
      Serial.println("Notification Sent: " + message);
    } else {
      Serial.println("Failed: Blynk not connected");
    }
    lastFanState = fanOn;
    lastNotificationTime = millis();
  }

  if (lightsOn != lastLightState) {
    String message = lightsOn
        ? "Lights ON (Darkness Detected)"
        : "Lights OFF";
    if (Blynk.connected()) {
      Blynk.logEvent("light_state_change", message);
      Serial.println("Notification Sent: " + message);
    }
    lastLightState = lightsOn;
    lastNotificationTime = millis();
  }
}
