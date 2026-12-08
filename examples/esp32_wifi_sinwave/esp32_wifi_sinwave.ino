#include <ESP8266WiFi.h>
#include <math.h>

const char* WIFI_SSID  = "YOUR_NETWORK";
const char* WIFI_SENHA = "YOUR_PASSWORD";

WiFiServer servidor(5000);
WiFiClient cliente;

const float DOIS_PI = 6.28318530718f;

// Frequência de cada onda em Hz.
const float frequencias[4] = {1.0f, 1.0f, 1.0f, 1.0f};

// Defasagens: 0°, 90°, 180° e 270°.
float fases[4] = {0.0f, 0.25f, 0.50f, 0.75f};

// 100 amostras por segundo.
const uint32_t INTERVALO_US = 10000;

uint32_t ultimaAmostraUs;
uint32_t sequencia = 0;

void setup() {
  Serial.begin(115200);

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_SENHA);

  Serial.print("Conectando ao Wi-Fi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  servidor.begin();

  Serial.println("\nServidor iniciado.");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
  Serial.println("Porta TCP: 5000");

  ultimaAmostraUs = micros();
}

void loop() {
  // Aceita um cliente por vez.
  if (!cliente || !cliente.connected()) {
    cliente.stop();

    WiFiClient novoCliente = servidor.accept();

    if (novoCliente) {
      cliente = novoCliente;
      cliente.setNoDelay(true);
      Serial.println("Cliente conectado.");
    }
  }

  const uint32_t agoraUs = micros();
  const uint32_t decorridoUs = agoraUs - ultimaAmostraUs;

  if (decorridoUs >= INTERVALO_US) {
    ultimaAmostraUs = agoraUs;

    const float dt = decorridoUs * 0.000001f;
    float ondas[4];

    for (uint8_t i = 0; i < 4; i++) {
      fases[i] += frequencias[i] * dt;
      fases[i] -= floorf(fases[i]);

      ondas[i] = sinf(DOIS_PI * fases[i]);
    }

    if (cliente && cliente.connected()) {
      char mensagem[160];

      // Uma linha JSON por amostra, contendo as quatro ondas.
      const int tamanho = snprintf(
        mensagem,
        sizeof(mensagem),
        "{\"seq\":%lu,\"ondas\":[%.5f,%.5f,%.5f,%.5f]}\n",
        (unsigned long)sequencia,
        ondas[0], ondas[1], ondas[2], ondas[3]
      );

      if (tamanho > 0 && tamanho < (int)sizeof(mensagem)) {
        cliente.write(
          reinterpret_cast<const uint8_t*>(mensagem),
          (size_t)tamanho
        );
      }
    }

    sequencia++;
  }

  yield();
}