#include <WiFi.h>
#include <HTTPClient.h>
#include <DHTesp.h>
#include <SPIFFS.h>
#include "config.h"

// ======================================================
// ================== VARIÁVEIS CONFIGURÁVEIS ============
// ======================================================

// --- PINOS ---
const int PIN_DHT   = 6;
const int PIN_TRIG  = 9;
const int PIN_ECHO  = 10;

// --- TEMPO ---
const int WIFI_TIMEOUT_MS = 5000;
const int LOOP_DELAY_MS   = 40000;
const int HTTP_TIMEOUT_MS = 15000;

// --- SENSOR ULTRASSOM ---
const int ULTRA_TIMEOUT_US = 25000;
const float SPEED_SOUND    = 0.034;
const float DIST_MAX_CM    = 400;

// --- FILTROS DHT ---
const float TEMP_MIN = -10;
const float TEMP_MAX = 60;
const float HUM_MIN  = 0;
const float HUM_MAX  = 100;

// --- LÓGICA DE CONFORTO ---
const float CONFORTO_TEMP_LIMITE   = 30.0;
const float CONFORTO_HUM_LIMITE    = 40.0;
const int   CONFORTO_PESSOAS_MAX   = 10;

// ======================================================
// ======================= CLASSES ======================
// ======================================================

class SensorDHT {
  private:
    DHTesp sensor;
    int pin;
  public:
    SensorDHT(int p) { pin = p; sensor.setup(pin, DHTesp::DHT11); }

    float getTemperature() {
      TempAndHumidity t = sensor.getTempAndHumidity();
      if (isnan(t.temperature) || t.temperature < TEMP_MIN || t.temperature > TEMP_MAX)
        return 0;
      return t.temperature;
    }

    float getHumidity() {
      TempAndHumidity t = sensor.getTempAndHumidity();
      if (isnan(t.humidity) || t.humidity < HUM_MIN || t.humidity > HUM_MAX)
        return 0;
      return t.humidity;
    }
};

class SensorUltrassom {
  private:
    int trig, echo;
  public:
    SensorUltrassom(int t, int e) {
      trig = t; echo = e;
      pinMode(trig, OUTPUT);
      pinMode(echo, INPUT);
    }

    float getDistance() {
      digitalWrite(trig, LOW); delayMicroseconds(2);
      digitalWrite(trig, HIGH); delayMicroseconds(10);
      digitalWrite(trig, LOW);

      long dur = pulseIn(echo, HIGH, ULTRA_TIMEOUT_US);
      float dist = (dur * SPEED_SOUND) / 2;

      if (dist <= 0 || dist > DIST_MAX_CM) return -1;
      return dist;
    }
};

class DataSender {
  private:
    String url;

  public:
    DataSender(String u) { url = u; }

    bool send(float temp, float hum, int pessoas, bool conforto) {
      if (WiFi.status() != WL_CONNECTED) return false;

      HTTPClient http;
      http.setTimeout(HTTP_TIMEOUT_MS);
      http.begin(url);
      http.addHeader("Content-Type", "application/json");

      struct tm timeinfo;
      getLocalTime(&timeinfo);
      char timestamp[40];
      strftime(timestamp, sizeof(timestamp), "%Y-%m-%dT%H:%M:%SZ", &timeinfo);

      String json = "{";
      json += "\"parada_id\":\"" + String(PARADA_ID) + "\",";
      json += "\"device_id\":\"" + String(DEVICE_ID) + "\",";
      json += "\"timestamp\":\"" + String(timestamp) + "\",";
      json += "\"temperatura\":" + String(temp,1) + ",";
      json += "\"umidade\":" + String(hum,1) + ",";
      json += "\"pessoas\":" + String(pessoas);
      json += "}";

      Serial.println(json);

      int code = http.POST(json);

      if (code > 0 && code < 400) {
        Serial.printf("API respondeu: %d\n", code);
        http.end();
        return true;
      }

      Serial.printf("Falha ao enviar: %d | %s\n", code, http.errorToString(code).c_str());
      http.end();
      return false;
    }
};

// ======================================================
// ====================== BUFFER SPIFFS =================
// ======================================================

void salvarBuffer(float temp, float hum, int pessoas, bool conforto) {
  File file = SPIFFS.open("/buffer.txt", FILE_APPEND);
  if (!file) return;

  String linha = String(temp,1) + "," + String(hum,1) + "," + String(pessoas) + "," + (conforto ? "1" : "0") + "\n";
  file.print(linha);
  file.close();
}

void enviarBuffer(DataSender &sender) {
  File file = SPIFFS.open("/buffer.txt", FILE_READ);
  if (!file) return;

  while (file.available()) {
    String linha = file.readStringUntil('\n');
    if (linha.length() < 3) continue;

    float t, h; int p; int conf;
    sscanf(linha.c_str(), "%f,%f,%d,%d", &t, &h, &p, &conf);

    if (!sender.send(t, h, p, conf == 1)) {
      Serial.println("Falha ao reenviar buffer!");
      return;
    }
    delay(500);
  }

  file.close();
  SPIFFS.remove("/buffer.txt");
}

// ======================================================
// ======================= WI-FI ========================
// ======================================================

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  WiFi.disconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_TIMEOUT_MS) {
    delay(500);
  }
}

// ======================================================
// ================== OBJETOS GLOBAIS ===================
// ======================================================

// Sensores
SensorDHT dht(PIN_DHT);
SensorUltrassom us(PIN_TRIG, PIN_ECHO);

// ---- AQUI ESTÁ A LINHA QUE VOCÊ PEDIU ----
// Ela usa SERVER_URL vindo do secrets.h
DataSender sender(SERVER_URL);

// Variáveis globais
int pessoas = 0;

// ======================================================
// ================= FUNÇÃO DE CONFORTO =================
// ======================================================

bool calcularConforto(float temp, float hum, int pessoas) {
  if ((temp > CONFORTO_TEMP_LIMITE && pessoas > CONFORTO_PESSOAS_MAX) ||
      hum < CONFORTO_HUM_LIMITE)
      return false;
  return true;
}

// ======================================================
// ======================= SETUP =========================
// ======================================================

void setup() {
  Serial.begin(115200);

  SPIFFS.begin(true);

  connectWiFi();
  configTime(-3 * 3600, 0, "pool.ntp.org", "time.nist.gov");
}

// ======================================================
// ======================== LOOP =========================
// ======================================================

void loop() {
  float temp = dht.getTemperature();
  float hum = dht.getHumidity();
  float dist = us.getDistance();

  if (dist > 0) pessoas++;

  bool conforto = calcularConforto(temp, hum, pessoas);

  Serial.printf("Temp: %.1f°C | Hum: %.1f%% | Dist: %.1fcm | Pessoas: %d | Conforto: %s\n",
                temp, hum, dist, pessoas, conforto ? "Sim" : "Não");

  connectWiFi();

  if (!sender.send(temp, hum, pessoas, conforto)) {
    salvarBuffer(temp, hum, pessoas, conforto);
  } else {
    enviarBuffer(sender);
  }

  delay(LOOP_DELAY_MS);
}
