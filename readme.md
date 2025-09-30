# Firmware ESP32 - Monitoramento de Parada BRT

Este firmware implementa a coleta de dados de temperatura, umidade e contagem de pessoas para uma parada de ônibus.

## Componentes

- ESP32-C3
- Sensor DHT11 (temperatura e umidade)
- Sensor de movimento (PIR ou ultrassônico) para contar pessoas
- LED indicador (simula LDR)

## Funcionalidades

- Leitura de temperatura, umidade e contagem de pessoas
- Aciona LED quando o ambiente está desconfortável
- Envia dados para ThingSpeak a cada 15 segundos
- Fail-safe: utiliza thresholds locais caso a API não responda

## Arquivos

- `src/main.ino` → código principal do ESP32
- `src/config.h` → configuração de WiFi, ThingSpeak e thresholds
