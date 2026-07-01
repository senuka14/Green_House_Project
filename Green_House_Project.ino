// 🌱 Blynk Template Credentials

/*#define BLYNK_TEMPLATE_ID   "TMPL60SlGb5Xg"
#define BLYNK_TEMPLATE_NAME "Green House"
#define BLYNK_AUTH_TOKEN    "mKMsOTFlKyeUNPonKA3JmjxWIgrb8jBm"
*/


#define BLYNK_TEMPLATE_ID "TMPL6KlLY3S7R"
#define BLYNK_TEMPLATE_NAME "Green house"
#define BLYNK_AUTH_TOKEN "sm1fFZ-BGIWY4M9xVOt7ACLT7T8lyocZ"

// 📚 Libraries
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>
#include <time.h>

// 📶 Wi-Fi Credentials
char ssid[] = "Punsith’s iPhone";
char pass[] = "00110011";

// ⏱️ Time Settings (Sri Lanka GMT+5:30)
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 19800;
const int daylightOffset_sec = 0;

// 🌡️ DHT22 Setup
#define DHTPIN 25
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

// 📟 Sensor Pins
#define MQ135_PIN     34
#define LDR_PIN       39
#define SOIL_PIN      35
#define TRIPWIRE_PIN  36  // HW-072 DO pin

// ⚡ Relay Pins (active LOW)
#define FAN_RELAY     32
#define LIGHT_RELAY   33
#define PUMP_RELAY    27
#define BUZZER_RELAY  14

// 🚦 Blynk Virtual Pins
#define VPIN_BUZZER_ENABLE   V13
#define VPIN_TRIPWIRE_ALARM  V14

// 🎚️ Thresholds                                              //ttttth        hold
float tempThreshold     = 30.0;
int   lightThreshold    = 30;
int   moistureThreshold = 40;
int   airThreshold      = 30;

// 🔁 Smoothing buffers
#define SMOOTH_N 10
int lightBuffer[SMOOTH_N], airBuffer[SMOOTH_N];
int lightIndex = 0, airIndex = 0;

// 🧠 Manual mode flag
bool manualMode = false;

// ⏲️ Blynk timer
BlynkTimer timer;

// 🔧 Moving average helper
int smooth(int* buffer, int& index, int newVal) {
  buffer[index] = newVal;
  index = (index + 1) % SMOOTH_N;
  int sum = 0;
  for (int i = 0; i < SMOOTH_N; i++) sum += buffer[i];
  return sum / SMOOTH_N;
}

// 🕒 Format local time as HH:MM:SS AM/PM
String getFormattedTime() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) return String("--:--");
  int h = timeinfo.tm_hour;
  int m = timeinfo.tm_min;
  int s = timeinfo.tm_sec;
  bool pm = (h >= 12);
  int dispH = h % 12;
  if (dispH == 0) dispH = 12;
  char buf[12];
  snprintf(buf, sizeof(buf), "%02d:%02d:%02d %s", dispH, m, s, pm ? "PM" : "AM");
  return String(buf);
}

// 📤 Read sensors, control relays, handle tripwire
void sendSensorData() {
  float temp = dht.readTemperature();
  float hum  = dht.readHumidity();

  int moistureRaw = analogRead(SOIL_PIN);
  int moisturePct = map(moistureRaw, 4095, 0, 0, 100);

  int lightRaw      = analogRead(LDR_PIN);
  int smoothedLight = smooth(lightBuffer, lightIndex, lightRaw);
  int lightPct      = map(smoothedLight, 0, 4095, 0, 100);

  int airRaw        = analogRead(MQ135_PIN);
  int smoothedAir   = smooth(airBuffer, airIndex, airRaw);
  int airQualityPct = map(smoothedAir, 0, 4095, 100, 0);

  struct tm timeinfo;
  getLocalTime(&timeinfo);
  int currentHour = timeinfo.tm_hour;
  bool isDaytime  = (currentHour >= 6 && currentHour <= 18);

  bool fanOn   = (airQualityPct < airThreshold) || (temp > tempThreshold);
  bool lightOn = isDaytime && (lightPct < lightThreshold);
  bool pumpOn  = (moisturePct < moistureThreshold);

  if (!manualMode) {
    digitalWrite(FAN_RELAY,   fanOn   ? LOW : HIGH);
    digitalWrite(LIGHT_RELAY, lightOn ? LOW : HIGH);
    digitalWrite(PUMP_RELAY,  pumpOn  ? LOW : HIGH);
    Blynk.virtualWrite(V5, fanOn);
    Blynk.virtualWrite(V6, lightOn);
    Blynk.virtualWrite(V7, pumpOn);
  }

  Blynk.virtualWrite(V0, temp);
  Blynk.virtualWrite(V1, hum);
  Blynk.virtualWrite(V2, moisturePct);
  Blynk.virtualWrite(V3, lightPct);
  Blynk.virtualWrite(V4, airQualityPct);

  // 🚨 Tripwire logic (exactly like test sketch)
  bool beamBroken = (digitalRead(TRIPWIRE_PIN) == HIGH);  // HIGH = BROKEN
  Serial.print("🔦 Tripwire: ");
  Serial.println(beamBroken ? "🚨 BROKEN" : "🔦 INTACT");

  if (beamBroken) {
    digitalWrite(BUZZER_RELAY, LOW);   // Buzzer ON
    Blynk.virtualWrite(VPIN_TRIPWIRE_ALARM, 1);
    Serial.println("🔔 Buzzer ON");
  } else {
    digitalWrite(BUZZER_RELAY, HIGH);  // Buzzer OFF
    Blynk.virtualWrite(VPIN_TRIPWIRE_ALARM, 0);
    Serial.println("🔕 Buzzer OFF");
  }

  // Serial debug
  Serial.println(F("----------------------------------------------"));
  Serial.print(F("🕒 Time: "));        Serial.println(getFormattedTime());
  Serial.print(F("🌡️ Temp: "));       Serial.print(temp); Serial.println(" °C");
  Serial.print(F("💧 Humidity: "));    Serial.print(hum);  Serial.println(" %");
  Serial.print(F("💡 Brightness: "));  Serial.print(lightPct); Serial.println(" %");
  Serial.print(F("🌾 Soil Moisture: "));Serial.print(moisturePct); Serial.println(" %");
  Serial.print(F("🧪 Air Quality: ")); Serial.print(airQualityPct); Serial.println(" %");
  Serial.print(F("🌀 Fan: "));         Serial.println(fanOn   ? "ON" : "OFF");
  Serial.print(F("🌞 Grow Light: "));  Serial.println(lightOn ? "ON" : "OFF");
  Serial.print(F("💧 Pump: "));        Serial.println(pumpOn  ? "ON" : "OFF");
  Serial.print(F("🔔 Buzzer: "));      Serial.println((digitalRead(BUZZER_RELAY) == LOW) ? "ON" : "OFF");
}

// 🛠️ Manual mode toggle
BLYNK_WRITE(V8) {
  manualMode = param.asInt();
  Serial.print(F("🛠️ Manual Mode: "));
  Serial.println(manualMode ? "ON" : "OFF");
}

// 🧑‍🔧 Manual relay controls
BLYNK_WRITE(V5) { if (manualMode) digitalWrite(FAN_RELAY,   param.asInt() ? LOW : HIGH); }
BLYNK_WRITE(V6) { if (manualMode) digitalWrite(LIGHT_RELAY, param.asInt() ? LOW : HIGH); }
BLYNK_WRITE(V7) { if (manualMode) digitalWrite(PUMP_RELAY,  param.asInt() ? LOW : HIGH); }

// 🎚️ Threshold sliders
BLYNK_WRITE(V9)  { tempThreshold     = param.asFloat(); }
BLYNK_WRITE(V10) { lightThreshold    = param.asInt();   }
BLYNK_WRITE(V11) { moistureThreshold = param.asInt();   }
BLYNK_WRITE(V12) { airThreshold      = param.asInt();   }

// 🔔 Buzzer enable switch (optional override)
BLYNK_WRITE(VPIN_BUZZER_ENABLE) {
  bool enable = param.asInt();
  Serial.print(F("🔔 Buzzer Enabled: "));
  Serial.println(enable ? "YES" : "NO");
  if (!enable) {
    digitalWrite(BUZZER_RELAY, HIGH);            // force buzzer OFF
    Blynk.virtualWrite(VPIN_TRIPWIRE_ALARM, 0);  // reset alarm widget
  }
}

// 🚀 Setup
void setup() {
  Serial.begin(115200);
  delay(1000);

    Serial.println(F("🔧 Starting setup..."));

  // 📶 Connect to Wi-Fi
  WiFi.begin(ssid, pass);
  Serial.print(F("📶 Connecting to Wi-Fi"));
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(F("."));
  }
  Serial.println(F("\n✅ Wi-Fi Connected"));
  Serial.print(F("📡 IP Address: "));
  Serial.println(WiFi.localIP());

  // 🔗 Connect to Blynk
  Blynk.config(BLYNK_AUTH_TOKEN);
  Blynk.connect();

  // ⏱️ Sync time from NTP
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  Serial.print(F("⏱️ Waiting for NTP sync"));
  struct tm timeinfo;
  while (!getLocalTime(&timeinfo)) {
    Serial.print(F("."));
    delay(1000);
  }
  Serial.println(F(" ✅ Time synced"));

  // 🌡️ Start DHT sensor
  dht.begin();

  // ⚡ Relay pin setup
  pinMode(FAN_RELAY,    OUTPUT_OPEN_DRAIN);
  pinMode(LIGHT_RELAY,  OUTPUT_OPEN_DRAIN);
  pinMode(PUMP_RELAY,   OUTPUT_OPEN_DRAIN);
  pinMode(BUZZER_RELAY, OUTPUT_OPEN_DRAIN);
  digitalWrite(FAN_RELAY,    HIGH);  // OFF
  digitalWrite(LIGHT_RELAY,  HIGH);  // OFF
  digitalWrite(PUMP_RELAY,   HIGH);  // OFF
  digitalWrite(BUZZER_RELAY, HIGH);  // OFF

  // 🔦 Tripwire pin setup (inverted logic)
  pinMode(TRIPWIRE_PIN, INPUT);                   //////////////////////////////////

  // ⏲️ Start periodic sensor task
  timer.setInterval(2000L, sendSensorData);

  Serial.println(F("🚀 Setup complete"));
}

// 🔄 Main loop
void loop() {
  Blynk.run();
  timer.run();
}