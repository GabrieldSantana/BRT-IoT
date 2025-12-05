
# BRT-IoT – Firmware ESP32 (Versão Atualizada)

Firmware utilizado para monitoramento ambiental e de lotação em pontos de ônibus do BRT, utilizando sensores conectados a um ESP32.

Esta versão substitui a integração antiga com o **ThingSpeak** e agora envia os dados diretamente para a **API oficial do sistema BRT**.

---

## 🚀 Funcionalidades

### ✔ Leitura de Sensores

- **Temperatura e Umidade** (DHT22 ou DHT11)
- **Contagem de Pessoas** usando **sensor ultrassônico**
- (Opcional) LED indicador de alerta — não implementado na versão atual

### ✔ Envio de Dados para API

O firmware envia dados no formato JSON para API no MongoDB.

### ✔ Sistema de Buffer (Fail-Safe)

Se a API estiver fora do ar, o firmware:

1. Armazena os dados em um arquivo local (`buffer.txt`) usando **SPIFFS**
2. Reenvia automaticamente quando a conexão for restabelecida

### ✔ Conforto Ambiental

Nível de conforto calculado com base em:

- Temperatura
- Umidade
- Presença de pessoas

### ✔ Intervalo de Envio

Os dados são enviados aproximadamente a cada: 40 segundos.

## 🔧 Requisitos

* ESP32 (WROOM, C3 ou equivalente)
* Biblioteca:
  * DHTesp
  * WiFi
  * HTTPClient
  * SPIFFS

## 📌 Diferenças para a versão antiga

### ❌ Removido:

* Envio para ThingSpeak
* LED/LDR incluído no README antigo, mas não usado no firmware atual
* `config.h` com configurações expostas

### ✔ Adicionado:

* Uso de `secrets.h` para credenciais
* Buffer com SPIFFS para tolerância a falhas
* Envio em JSON via POST
* Nova lógica de conforto
* Intervalo de 40s

## 🛠 Como compilar

1. Instale o ESP32 no Arduino IDE ou PlatformIO
2. Adicione o arquivo `secrets.h`
3. Compile e envie para a placa

## 📡 Exemplo de Payload Enviado

<pre class="overflow-visible!" data-start="2765" data-end="2890"><div class="contain-inline-size rounded-2xl corner-superellipse/1.1 relative bg-token-sidebar-surface-primary"><div class="sticky top-9"><div class="absolute end-0 bottom-0 flex h-9 items-center pe-2"><div class="bg-token-bg-elevated-secondary text-token-text-secondary flex items-center gap-4 rounded-sm px-2 font-sans text-xs"></div></div></div><div class="overflow-y-auto p-4" dir="ltr"><code class="whitespace-pre! language-json"><span><span>{</span><span>
  </span><span>"temperatura"</span><span>:</span><span></span><span>26.5</span><span>,</span><span>
  </span><span>"umidade"</span><span>:</span><span></span><span>58.0</span><span>,</span><span>
  </span><span>"pessoas"</span><span>:</span><span></span><span>3</span><span>,</span><span>
  </span><span>"conforto"</span><span>:</span><span></span><span>"moderado"</span><span>,</span><span>
  </span><span>"timestamp"</span><span>:</span><span></span><span>1712345678</span><span>
</span><span>}</span></span></code></div></div></pre>
