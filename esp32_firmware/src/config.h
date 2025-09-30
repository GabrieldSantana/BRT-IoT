// Configurações do ESP32

// WiFi
const char* ssid = "SEU_WIFI";
const char* password = "SUA_SENHA";

// ThingSpeak
String apiKey = "SUA_API_KEY";
const char* server = "http://api.thingspeak.com/update";

// Thresholds locais
float tempMax = 30.0;     // Temperatura máxima confortável
float umiMin = 40.0;      // Umidade mínima confortável
int pessoasMax = 10;      // Máximo de pessoas antes de desconforto
