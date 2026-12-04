
#include <Arduino.h>

// ==========================================================
// CONFIGURACOES
// ==========================================================

#define ECG_PIN             0
#define SAMPLE_RATE_HZ      500
#define SAMPLE_PERIOD_US    (1000000UL / SAMPLE_RATE_HZ)

#define ADC_RESOLUTION      12

// ==========================================================
// VARIAVEIS
// ==========================================================

uint16_t sequenceNumber = 0;

uint32_t nextSampleTime = 0;
uint32_t lastMetadataTime = 0;

// ==========================================================
// METADADOS DO PROTOCOLO SISTOLE
// ==========================================================

void sendMetadata() {

  Serial.println(
    "#fs=500;bits=12;vref=2.5;fw=esp32c3-sistole-0.1;lo=0"
  );
}

// ==========================================================
// SETUP
// ==========================================================

void setup() {

  Serial.begin(230400);

  // Configuracao do ADC
  analogReadResolution(ADC_RESOLUTION);

  analogSetPinAttenuation(ECG_PIN, ADC_11db);

  // Inicializacao do temporizador
  nextSampleTime = micros() + SAMPLE_PERIOD_US;

  lastMetadataTime = millis();
}

// ==========================================================
// LOOP
// ==========================================================

void loop() {

  // --------------------------------------------------------
  // Envio periodico de metadados
  // --------------------------------------------------------

  if (Serial && millis() - lastMetadataTime >= 1000) {

    sendMetadata();

    lastMetadataTime = millis();
  }

  // --------------------------------------------------------
  // Aquisicao temporizada
  // --------------------------------------------------------

  uint32_t currentTime = micros();

  if ((int32_t)(currentTime - nextSampleTime) >= 0) {

    nextSampleTime += SAMPLE_PERIOD_US;

    if (Serial) {

      // Leitura ADC bruta: 0 a 4095
      uint16_t adcValue = analogRead(ECG_PIN);

      // Transmissao CSV:
      // seq,adc,lo

      Serial.printf(
        "%u,%u,0\n",
        (unsigned int)sequenceNumber,
        (unsigned int)adcValue
      );

      // Incrementa contador de amostras
      sequenceNumber++;
    }

    // Evita rajadas de amostras caso ocorra atraso
    uint32_t endTime = micros();

    if ((int32_t)(endTime - nextSampleTime) >=
        (int32_t)SAMPLE_PERIOD_US) {

      nextSampleTime = endTime + SAMPLE_PERIOD_US;
    }
  }
}
