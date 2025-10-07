#include <WiFi.h>
#include <HTTPClient.h>
#include "DHT.h"

// ==== CONFIGURAÇÕES DO SENSOR E PINOS ====
#define DHTPIN 3        
#define DHTTYPE DHT22
#define TRIG_PIN 2   
#define ECHO_PIN 1  
#define LED_PIN 9   

// ==== CONFIGURAÇÃO DE REDE (Wokwi usa Wi-Fi simulado) ====
const char* ssid = "Wokwi-GUEST";
const char* password = "";

// ==== CONFIGURAÇÃO DO THINGSPEAK ====
String apiKey = "YOUR_API_KEY";  // <-- SUBSTITUA pela sua API KEY do ThingSpeak
const char* server = "http://api.thingspeak.com/update";

// ==== VARIÁVEIS DE LEITURA ====
DHT dht(DHTPIN, DHTTYPE);
float temperatura;
float umidade;
long duracao;
int distancia;
int pessoas = 0;
bool ledStatus = false;

// ==== FUNÇÃO: mede distância com sensor ultrassônico ====
int medirDistancia() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  duracao = pulseIn(ECHO_PIN, HIGH);
  distancia = duracao * 0.034 / 2;
  return distancia;
}

// ==== SETUP ====
void setup() {
  Serial.begin(115200);
  dht.begin();
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);

  Serial.println("=== SmartStop IoT ===");
  Serial.print("Conectando-se ao WiFi: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\n✅ WiFi conectado!");
  Serial.print("Endereço IP: ");
  Serial.println(WiFi.localIP());
}

// ==== LOOP PRINCIPAL ====
void loop() {
  // Leitura dos sensores
  temperatura = dht.readTemperature();
  umidade = dht.readHumidity();
  int distanciaAtual = medirDistancia();

  // Simula contagem simples de pessoas (teste)
  if (distanciaAtual < 50) {
    pessoas++;
  }

  // Lógica de automação local
  if ((temperatura > 30 && pessoas > 10) || (umidade < 40)) {
    digitalWrite(LED_PIN, HIGH);
    ledStatus = true;
  } else {
    digitalWrite(LED_PIN, LOW);
    ledStatus = false;
  }

  // Exibe no Serial Monitor
  Serial.println("==============================");
  Serial.print("Temperatura: "); Serial.print(temperatura); Serial.println(" °C");
  Serial.print("Umidade: "); Serial.print(umidade); Serial.println(" %");
  Serial.print("Pessoas detectadas: "); Serial.println(pessoas);
  Serial.print("LED Status: "); Serial.println(ledStatus ? "DESCONFORTO" : "CONFORTO");
  Serial.println("==============================");

  // ==== ENVIO AO THINGSPEAK ====
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    String url = String(server) + "?api_key=" + apiKey +
                 "&field1=" + String(temperatura) +
                 "&field2=" + String(umidade) +
                 "&field3=" + String(pessoas) +
                 "&field4=" + String(ledStatus);
    
    http.begin(url);
    int httpCode = http.GET();

    if (httpCode > 0) {
      Serial.println("📡 Dados enviados ao ThingSpeak com sucesso!");
    } else {
      Serial.println("⚠️ Erro ao enviar dados!");
    }
    http.end();
  } else {
    Serial.println("🚫 WiFi desconectado!");
  }

  delay(20000); // intervalo de 20 segundos (mínimo recomendado pelo ThingSpeak)
}
