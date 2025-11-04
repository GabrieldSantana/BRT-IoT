# 🛰️ Firmware ESP32 - Monitoramento de Parada BRT

Este firmware implementa a coleta de dados de **temperatura**, **umidade** e **contagem de pessoas** para uma parada de ônibus inteligente.  
Os dados são enviados a uma API (ThingSpeak ou servidor local) e armazenados temporariamente no ESP32 em caso de falha de conexão.

---

## ⚙️ Componentes

- **ESP32-C3**
- **Sensor DHT11** → temperatura e umidade  
- **Sensor Ultrassônico (ou PIR)** → contagem de pessoas  
- **LED indicador** → simula alerta visual  

---

## 🚀 Funcionalidades

- Leitura de **temperatura**, **umidade** e **presença de pessoas**  
- Acionamento de LED conforme condições de conforto  
- Envio periódico dos dados para uma API REST  
- **Fail-safe:** dados armazenados em buffer (`SPIFFS`) se a conexão falhar  
- Reconexão automática do Wi-Fi  
- Estrutura modular por classes para sensores e comunicação  

---

## 📁 Estrutura de Arquivos

```
📦 Firmware-ESP32
 ┣ 📂 src
 ┃ ┣ 📜 main.ino           → código principal
 ┃ ┣ 📜 config.h           → parâmetros gerais (thresholds, intervalos, etc.)
 ┃ ┣ 📜 secrets.h          → credenciais privadas (Wi-Fi, servidor)
 ┣ 📜 .gitignore           → impede upload de secrets.h
 ┗ 📜 README.md            → este documento
```

---

## 🔐 Configuração de Credenciais (secrets.h)

Para proteger suas informações sensíveis (como SSID, senha e URL da API), **não as insira diretamente no código principal**.  
Em vez disso, crie um arquivo chamado **`src/secrets.h`** com o seguinte conteúdo:

```cpp
// secrets.h
#ifndef SECRETS_H
#define SECRETS_H

#define SSID "NomeDaRedeWiFi"
#define PASSWORD "SenhaSegura123"
#define SERVER_URL "https://api.seuservidor.com/endpoint"

#endif
```

---

## 🧱 .gitignore

Certifique-se de que o arquivo `.gitignore` contenha a linha abaixo para **evitar subir o arquivo de credenciais** ao GitHub:

```
# Credenciais privadas
src/secrets.h
```

---

## 🧩 Como funciona

1. O firmware lê as variáveis `SSID`, `PASSWORD` e `SERVER_URL` do arquivo `secrets.h`.  
2. Os sensores coletam temperatura, umidade e contagem de pessoas.  
3. Os dados são enviados via HTTP para a API configurada.  
4. Caso o envio falhe, as leituras são salvas em `/buffer.txt` no sistema de arquivos `SPIFFS`.  
5. Quando a conexão é restabelecida, o buffer é reenviado automaticamente.  

---

## 🛠️ Tecnologias Utilizadas

- **Linguagem:** C++ (Arduino Framework)  
- **Bibliotecas:**  
  - `WiFi.h` → conexão à rede  
  - `HTTPClient.h` → requisições HTTP  
  - `DHTesp.h` → leitura de sensores DHT  
  - `SPIFFS.h` → armazenamento interno no ESP32  

---

## 📡 Intervalo de Atualização

O firmware realiza uma nova leitura e tentativa de envio a cada **40 segundos** (`delay(40000)`), podendo ser ajustado conforme necessidade no código principal.

---

## 🧠 Dica de Segurança Extra

Para projetos sensíveis ou em produção:
- Use **LittleFS/Preferences** para armazenar credenciais configuráveis via interface web;  
- Ative **Secure Boot** e **Flash Encryption** (disponível no ESP32 original);  
- Evite mensagens de log com senhas ou URLs sensíveis.
