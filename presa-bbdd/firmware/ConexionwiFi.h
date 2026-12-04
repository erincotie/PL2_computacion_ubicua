#ifndef CONEXION_WIFI_H
#define CONEXION_WIFI_H

#include <Arduino.h>
#include <WiFi.h>

// Datos de tu red
const char* ssid = "TULSA_KING";
const char* password = "Laisladelastentaciones01*";

void conectarWiFi() {

  Serial.println("Conectando al WiFi...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  while (WiFi.waitForConnectResult() != WL_CONNECTED) {

    Serial.println("Error de conexion. Reiniciando...");

    delay(5000);
    ESP.restart();
  }

  Serial.println("WiFi conectado");

  Serial.print("Direccion IP: ");
  Serial.println(WiFi.localIP());
}

#endif
