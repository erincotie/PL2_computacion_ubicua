#ifndef CONFIGURACION_OTA_H
#define CONFIGURACION_OTA_H

#include <Arduino.h>
#include <ArduinoOTA.h>

uint32_t last_ota_time = 0;

void iniciarOTA() {

  ArduinoOTA
    .onStart([]() {

      String type;

      if (ArduinoOTA.getCommand() == U_FLASH) {
        type = "sketch";
      } else {
        type = "filesystem";
      }

      Serial.println("Start updating " + type);
    })

    .onEnd([]() {
      Serial.println("\nEnd");
    })

    .onProgress([](unsigned int progress,
                   unsigned int total) {

      if (millis() - last_ota_time > 500) {

        if (total > 0) {
          Serial.printf(
            "Progress: %u%%\n",
            (unsigned int)((uint64_t)progress * 100 / total)
          );
        }

        last_ota_time = millis();
      }
    })

    .onError([](ota_error_t error) {

      Serial.printf("Error[%u]: ", error);

      if (error == OTA_AUTH_ERROR) {
        Serial.println("Auth Failed");

      } else if (error == OTA_BEGIN_ERROR) {
        Serial.println("Begin Failed");

      } else if (error == OTA_CONNECT_ERROR) {
        Serial.println("Connect Failed");

      } else if (error == OTA_RECEIVE_ERROR) {
        Serial.println("Receive Failed");

      } else if (error == OTA_END_ERROR) {
        Serial.println("End Failed");
      }
    });

  // Configura una contraseña OTA antes
  // de usarlo en una red compartida.
  // ArduinoOTA.setPassword("TU_CLAVE_OTA");

  ArduinoOTA.begin();

  Serial.println("OTA listo");
}

void gestionarOTA() {
  ArduinoOTA.handle();
}

#endif
