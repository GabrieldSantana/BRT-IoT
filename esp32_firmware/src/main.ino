#include <WiFi.h>
#include <HTTPClient.h>
#include <DHTesp.h>
#include <SPIFFS.h>
#include "config.h"

// ======== PINOS ========
#define pinDHT 6
#define pinTRIG 9
#define pinECHO 10

// ======== WIFI E API ========
const char* ssid = SSID;
const char* password = PASSWORD;
const char* serverUrl = SERVER_URL;

// ======== CLASSES ========

// --- Classe Sensor DHT ---
class SensorDHT {
  private:
    DHTesp sensor;
    int pin;
  public:
    SensorDHT(int p) { pin = p; sensor.setup(pin, DHTesp::DHT11); }

    float getTemperature() {
      TempAndHumidity t = sensor.getTempAndHumidity();
      return cleanTemperature(t.temperature);
    }

    float getHumidity() {
      TempAndHumidity t = sensor.getTempAndHumidity();
      return cleanHumidity(t.humidity);
    }

  private:
    float cleanTemperature(float temp) {
      if (isnan(temp) || temp < -10 || temp > 60) return 0;
      return temp;
    }
    float cleanHumidity(float hum) {
      if (isnan(hum) || hum < 0 || hum > 100) return 0;
      return hum;
    }
};

// --- Classe Sensor Ultrassom ---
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
      long dur = pulseIn(echo, HIGH, 25000); // timeout 25ms
      float dist = (dur * 0.034) / 2;
      if (dist <= 0 || dist > 400) return -1;
      return dist;
    }
};

// --- Classe de envio de dados ---
class DataSender {
  private:
    String url;
  public:
    DataSender(String u) { url = u; }

    bool send(float temp, float hum, int pessoas) {
      if (WiFi.status() != WL_CONNECTED) return false;

      HTTPClient http;
      http.setTimeout(15000);
      http.begin(url);
      http.addHeader("Content-Type", "application/json");

      String json = "{";
      json += "\"temperatura\":" + String(temp, 1) + ",";
      json += "\"umidade\":" + String(hum, 1) + ",";
      json += "\"pessoas\":" + String(pessoas);
      json += "}";

      int code = http.POST(json);
      if (code > 0 && code < 400) {
        Serial.printf("API respondeu: %d\n", code);
        http.end();
        return true;
      } else {
        Serial.printf("Falha ao enviar: %s\n", http.errorToString(code).c_str());
        http.end();
        return false;
      }
    }
};

// ======== BUFFER SPIFFS ========
void salvarBuffer(float temp, float hum, float pessoas) {
  File file = SPIFFS.open("/buffer.txt", FILE_APPEND);
  if (!file) {
    Serial.println("Erro ao abrir buffer!");
    return;
  }
  String linha = String(temp,1) + "," + String(hum,1) + "," + String(pessoas) + "\n";
  file.print(linha);
  file.close();
  Serial.println("Dados salvos no buffer.");
}

void enviarBuffer(DataSender &sender) {
  File file = SPIFFS.open("/buffer.txt", FILE_READ);
  if (!file) return;

  Serial.println("Enviando dados do buffer...");
  while(file.available()) {
    String linha = file.readStringUntil('\n');
    if(linha.length() < 3) continue;

    float t,h,p;
    sscanf(linha.c_str(), "%f,%f,%f", &t,&h,&p);
    if(sender.send(t,h,p)) delay(500);
    else {
      Serial.println("Falha ao reenviar buffer, abortando.");
      file.close();
      return;
    }
  }
  file.close();
  SPIFFS.remove("/buffer.txt");
  Serial.println("Buffer limpo.");
}

// ======== FUNÇÃO DE REDE ========
void connectWiFi() {
  if(WiFi.status() == WL_CONNECTED) return;

  Serial.print("Reconectando Wi-Fi");
  WiFi.disconnect(true);
  WiFi.begin(ssid,password);

  unsigned long start = millis();
  while(WiFi.status() != WL_CONNECTED && millis() - start < 5000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(WiFi.status() == WL_CONNECTED ? "\nWi-Fi reconectado!" : "\nFalha ao reconectar Wi-Fi.");
}

// ======== OBJETOS ========
SensorDHT dht(pinDHT);
SensorUltrassom us(pinTRIG, pinECHO);
DataSender sender(serverUrl);

int pessoas = 0;

// ======== SETUP ========
void setup() {
  Serial.begin(115200);

  if(!SPIFFS.begin(true)) {
    Serial.println("Erro ao iniciar SPIFFS!");
    SPIFFS.format();
    SPIFFS.begin(true);
  }

  connectWiFi();
  Serial.println("Sistema iniciado!");
}

// ======== LOOP PRINCIPAL ========
void loop() {
  float temp = dht.getTemperature();
  float hum = dht.getHumidity();
  float dist = us.getDistance();

  // Contagem simples de pessoas
  if(dist > 0) pessoas++;

  // Serial
  Serial.printf("Temp: %.1f °C | Hum: %.1f %% | Dist: %.1f cm | Pessoas: %d\n", temp, hum, dist, pessoas);

  // Avisos
  if(hum < 20) Serial.println("!!! AVISO: UMIDADE BAIXA !!!");
  if(temp > 30) Serial.println("!!! AVISO: TEMPERATURA ALTA !!!");

  // Reconecta Wi-Fi se necessário
  connectWiFi();

  // Envio para API ou salva no buffer
  if(!sender.send(temp, hum, pessoas)) {
    salvarBuffer(temp, hum, pessoas);
  } else {
    enviarBuffer(sender);
  }

  delay(40000);
}