#include <WiFi.h>
#include <HTTPClient.h>
#include "DHT.h"
#include "config.h"

#define DHTPIN 4
#define DHTTYPE DHT11
#define PIRPIN 5
#define LEDPIN 2

DHT dht(DHTPIN, DHTTYPE);
int pessoas = 0;
unsigned long lastUpdate = 0;

void setup() {
  Serial.begin(115200);
  dht.begin();
  pinMode(PIRPIN, INPUT);
  pinMode(LEDPIN, OUTPUT);

  WiFi.begin(ssid, password);
  Serial.print("Conectando ao WiFi...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }
  Serial.println("\nWiFi conectado!");
}

void loop() {
  float temp = dht.readTemperature();
  float umi = dht.readHumidity();
  int movimento = digitalRead(PIRPIN);

  if (movimento == HIGH) {
    pessoas++;
    delay(2000);
  }

  bool desconforto = (temp > tempMax && pessoas > pessoasMax) || (umi < umiMin);
  digitalWrite(LEDPIN, desconforto ? HIGH : LOW);

  if (millis() - lastUpdate > 15000) {
    if (WiFi.status() == WL_CONNECTED) {
      HTTPClient http;
      String url = String(server) + "?api_key=" + apiKey +
                   "&field1=" + String(temp) +
                   "&field2=" + String(umi) +
                   "&field3=" + String(pessoas) +
                   "&field4=" + String(desconforto);
      http.begin(url);
      http.GET();
      http.end();
    }
    lastUpdate = millis();
  }
}
