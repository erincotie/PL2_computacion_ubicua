#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>

#include "ConexionwiFi.h"
#include "ConfiguracionOTA.h"

// ========== CONFIGURACION MQTT ==========

const char* mqtt_server = "192.168.1.146";
const char* mqtt_topic_sensores = "prueba/esp32/sensores";
const char* mqtt_topic_actuadores = "prueba/esp32/actuadores";
const char* mqtt_topic_control = "prueba/esp32/control";

WiFiClient espClient;
PubSubClient client(espClient);

unsigned long ultimoEnvioMQTT = 0;
unsigned long ultimaReconexionMQTT = 0;
const unsigned long intervaloMQTT = 10000;
const unsigned long intervaloReconexion = 5000;

// ========== PINES ==========

const int pinLDR = 34;

const int led1 = 18;
const int led2 = 19;

const int pinVibracion = 27;
const int pinBuzzer = 26;

const int pinAgua = 32;
const int pinServo = 13;
const int pinBomba = 23;

// ========== OBJETOS ==========

Servo servoAgua;
WebServer servidor(80);

// ========== CONFIGURACION ==========

const int umbralLuz = 1800;
const int vibracionActiva = HIGH;

const int nivelAlto = 1633;
const int nivelBajo = 600;

// Servo de rotacion continua
const int servoParado = 1500;
const int servoAbrir = 1700;
const int servoCerrar = 1300;

// Seguridad del motor
const unsigned long tiempoSeguridad = 500;

// ========== VARIABLES ==========

bool ledsEncendidos = false;
bool bombaEncendida = false;
bool motorGirando = false;

unsigned long ultimaOrdenMotor = 0;
unsigned long ultimoMonitor = 0;

int luz = 0;
int agua = 0;
int vibracion = 0;
float aguaPorcentaje = 0;
const unsigned long tiempoCompuerta = 800;
const unsigned long tiempoVibracion = 3000;
const unsigned long tiempoSirena = 5000;
const unsigned long intervaloSirena = 500;
bool modoAutomatico = true;
bool compuertaAbierta = false; // Arrancar con la compuerta fisicamente cerrada
bool contandoVibracion = false;
bool alarmaDisparada = false;
bool sirenaActiva = false;
unsigned long inicioVibracion = 0;
unsigned long inicioSirena = 0;
struct EstadoMQTT {
  int luz, agua, vibracion;
  float porcentaje;
  bool leds, bomba, motor, compuerta, sirena, automatico;
};
QueueHandle_t colaMQTT = nullptr;

enum OrdenMQTT {
  LED_ON,
  LED_OFF,
  BOMBA_ON,
  BOMBA_OFF,
  MOTOR_IZQUIERDA,
  MOTOR_DERECHA,
  MOTOR_STOP,
  MODO_MANUAL,
  MODO_AUTO
};

QueueHandle_t colaOrdenes = nullptr;

// ========== PAGINA WEB ==========

const char paginaWeb[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="es">

<head>
<meta charset="UTF-8">
<meta name="viewport"
content="width=device-width, initial-scale=1">

<title>Control ESP32</title>

<style>

body {
  font-family: Arial, sans-serif;
  background: #101827;
  color: white;
  text-align: center;
  margin: 0;
  padding: 20px;
}

h1 {
  color: #38bdf8;
}

.panel {
  background: #1e293b;
  border-radius: 15px;
  padding: 20px;
  margin: 20px auto;
  max-width: 420px;
}

button {
  border: none;
  border-radius: 10px;
  padding: 18px;
  margin: 7px;
  font-size: 17px;
  font-weight: bold;
  color: white;
  cursor: pointer;
  touch-action: none;
  user-select: none;
}

.motor {
  background: #2563eb;
  width: 42%;
}

.encender {
  background: #16a34a;
}

.apagar {
  background: #dc2626;
}

button:active {
  opacity: 0.6;
}

.estado {
  font-size: 18px;
  margin: 10px;
}

</style>
</head>

<body>

<h1>CONTROL ESP32</h1>
<div class="panel">
<h2>Modo de control</h2>
<button class="motor" onclick="enviar('/modo/manual')">MANUAL</button>
<button class="encender" onclick="if(confirm('Confirma que la compuerta esta fisicamente cerrada')) enviar('/modo/auto')">AUTOMATICO</button>
<p id="estadoModo">Automatico</p>
<p id="estadoCompuerta">Compuerta: --</p>
<p id="estadoSirena">Sirena: --</p>
<p>En automatico, los mandos manuales no actuan.</p>
</div>

<div class="panel">

<h2>Servomotor</h2>

<button class="motor"
onpointerdown="iniciarMotor('izquierda', event)">
IZQUIERDA
</button>

<button class="motor"
onpointerdown="iniciarMotor('derecha', event)">
DERECHA
</button>

<p id="estadoMotor">Motor detenido</p>

</div>

<div class="panel">

<h2>Luces LED</h2>

<button class="encender"
onclick="enviar('/led/on')">
ENCENDER
</button>

<button class="apagar"
onclick="enviar('/led/off')">
APAGAR
</button>

<p id="estadoLeds">LEDs apagados</p>

</div>

<div class="panel">

<h2>Bomba de agua</h2>

<button class="encender"
onclick="enviar('/bomba/on')">
ENCENDER
</button>

<button class="apagar"
onclick="enviar('/bomba/off')">
APAGAR
</button>

<p id="estadoBomba">Bomba apagada</p>

</div>

<div class="panel">

<h2>Sensores</h2>

<p id="sensorLuz">Luz: --</p>
<p id="sensorAgua">Agua: --</p>
<p id="sensorVibracion">Vibracion: --</p>

</div>

<script>

let intervaloMotor = null;
let motorActivo = false;
let punteroActivo = null;

function enviar(ruta) {
  return fetch(ruta, {cache: 'no-store'})
    .then(r => { if (!r.ok) throw new Error('Orden rechazada: ' + r.status); return r; })
    .catch(error => console.log(error));
}

function iniciarMotor(direccion, evento) {

  if (motorActivo) return;

  evento.preventDefault();

  motorActivo = true;
  punteroActivo = evento.pointerId;

  // Captura el puntero para detectar cuando se suelta
  evento.currentTarget.setPointerCapture(
    evento.pointerId
  );

  document.getElementById("estadoMotor")
    .innerText = "Motor girando: " + direccion;

  enviar("/motor/" + direccion);

  // Mantiene el movimiento enviando ordenes
  intervaloMotor = setInterval(() => {
    if (motorActivo) {
      enviar("/motor/" + direccion);
    }
  }, 150);

}

function detenerMotor() {

  if (!motorActivo) return;

  motorActivo = false;
  punteroActivo = null;

  clearInterval(intervaloMotor);
  intervaloMotor = null;

  enviar("/motor/stop");

  document.getElementById("estadoMotor")
    .innerText = "Motor detenido";
}

// Detectar cuando se suelta el boton
document.addEventListener("pointerup", detenerMotor);
document.addEventListener("pointercancel", detenerMotor);

// Seguridad si se cambia de pestaña
document.addEventListener("visibilitychange", () => {
  if (document.hidden) detenerMotor();
});

window.addEventListener("blur", detenerMotor);
window.addEventListener("pagehide", detenerMotor);

// Actualizar sensores y estados
async function actualizarEstado() {

  try {

    const respuesta = await fetch("/estado", {
      cache: "no-store"
    });

    const datos = await respuesta.json();

    document.getElementById("sensorLuz")
      .innerText = "Luz: " + datos.luz;

    document.getElementById("sensorAgua")
      .innerText = "Agua: " + datos.aguaPorcentaje.toFixed(1) + "% (ADC: " + datos.agua + ")";
    document.getElementById("estadoModo").innerText = datos.automatico ? "Automatico" : "Manual";
    document.getElementById("estadoCompuerta").innerText = datos.automatico ? (datos.motor ? "Compuerta en movimiento" : (datos.compuerta ? "Compuerta abierta (estimada)" : "Compuerta cerrada (estimada)")) : "Compuerta: posicion manual";
    document.getElementById("estadoSirena").innerText = datos.sirena ? "Sirena activa" : "Sirena apagada";

    document.getElementById("sensorVibracion")
      .innerText = "Vibracion: " + datos.vibracion;

    document.getElementById("estadoLeds")
      .innerText = datos.leds ?
      "LEDs encendidos" : "LEDs apagados";

    document.getElementById("estadoBomba")
      .innerText = datos.bomba ?
      "Bomba encendida" : "Bomba apagada";

  } catch(error) {
    console.log("Error al consultar estado");
  }

}

setInterval(actualizarEstado, 1000);
actualizarEstado();

</script>

</body>
</html>
)rawliteral";

// ========== FUNCIONES ==========

void controlarLeds(bool encender) {

  ledsEncendidos = encender;

  digitalWrite(led1, encender ? HIGH : LOW);
  digitalWrite(led2, encender ? HIGH : LOW);
}

void controlarBomba(bool encender) {

  bombaEncendida = encender;

  digitalWrite(pinBomba, encender ? LOW : HIGH);

  Serial.println(encender ?
    "Bomba ENCENDIDA" : "Bomba APAGADA");
}

void moverMotor(int velocidad) {

  servoAgua.writeMicroseconds(velocidad);

  motorGirando = true;
  ultimaOrdenMotor = millis();
}

void detenerMotor() {

  servoAgua.writeMicroseconds(servoParado);

  motorGirando = false;
}

// ========== AUTOMATIZACION ==========
void actualizarAutomatismos(unsigned long ahora) {
  // Sirena independiente del modo manual/automatico.
  if (vibracion == vibracionActiva) {
    if (!contandoVibracion) {
      contandoVibracion = true;
      inicioVibracion = ahora;
    }
    if (!alarmaDisparada && !sirenaActiva &&
        ahora - inicioVibracion >= tiempoVibracion) {
      alarmaDisparada = true;
      sirenaActiva = true;
      inicioSirena = ahora;
    }
  } else {
    contandoVibracion = false;
    alarmaDisparada = false;
  }
  if (sirenaActiva && ahora - inicioSirena >= tiempoSirena) {
    sirenaActiva = false;
  }
  digitalWrite(pinBuzzer, sirenaActiva &&
    ((ahora - inicioSirena) / intervaloSirena) % 2 == 0 ? HIGH : LOW);

  if (!modoAutomatico) return;

  // Bomba: histeresis 40%-60%.
  if (!bombaEncendida && aguaPorcentaje < 40.0f) controlarBomba(true);
  else if (bombaEncendida && aguaPorcentaje >= 60.0f) controlarBomba(false);

  // Luz: se supone que una lectura baja significa oscuridad.
  bool noche = luz > umbralLuz;
  if (noche != ledsEncendidos) controlarLeds(noche);

  // Un solo pulso por cambio de estado, no repetir mientras siga alto/bajo.
  if (!motorGirando) {
    if (!compuertaAbierta && agua >= 1625) {
        moverMotor(servoAbrir);
        compuertaAbierta = true;
        Serial.println("ABRIENDO COMPUERTAS");
    } else if (compuertaAbierta && agua <= 1605) {
        moverMotor(servoCerrar);
        compuertaAbierta = false;
        Serial.println("CERRANDO COMPUERTAS");
    }
}
}

// ========== FUNCIONES MQTT ==========
void callback(char* topic, byte* payload, unsigned int length) {

  if (strcmp(topic, mqtt_topic_control) != 0) {
    return;
  }

  JsonDocument doc;

  if (deserializeJson(doc, payload, length)) {
    Serial.println("Error al interpretar orden MQTT");
    return;
  }

  String dispositivo = doc["dispositivo"] | "";
  String estado = doc["estado"] | "";

  OrdenMQTT orden;

  if (dispositivo == "leds" && estado == "ON") {
    orden = LED_ON;
  }
  else if (dispositivo == "leds" && estado == "OFF") {
    orden = LED_OFF;
  }
  else if (dispositivo == "bomba" && estado == "ON") {
    orden = BOMBA_ON;
  }
  else if (dispositivo == "bomba" && estado == "OFF") {
    orden = BOMBA_OFF;
  }
  else if (dispositivo == "motor" && estado == "IZQUIERDA") {
    orden = MOTOR_IZQUIERDA;
  }
  else if (dispositivo == "motor" && estado == "DERECHA") {
    orden = MOTOR_DERECHA;
  }
  else if (dispositivo == "motor" && estado == "STOP") {
    orden = MOTOR_STOP;
  }
  else if (dispositivo == "modo" && estado == "MANUAL") {
    orden = MODO_MANUAL;
  }
  else if (dispositivo == "modo" && estado == "AUTO") {

    bool cierreConfirmado = doc["compuertaCerrada"] | false;

    if (!cierreConfirmado) {
      Serial.println("Confirma el cierre de la compuerta");
      return;
    }

    orden = MODO_AUTO;
  }
  else {
    Serial.println("Orden MQTT desconocida");
    return;
  }

  if (colaOrdenes != nullptr &&
      xQueueSend(colaOrdenes, &orden, 0) == pdTRUE) {
    Serial.println("Orden MQTT recibida");
  } else {
    Serial.println("No se pudo guardar la orden MQTT");
  }
}

void reconnect() {
  if (WiFi.status() != WL_CONNECTED || client.connected()) {
    return;
  }

  if (millis() - ultimaReconexionMQTT >= intervaloReconexion) {
    ultimaReconexionMQTT = millis();

    Serial.println("Conectando al broker MQTT...");

    if (client.connect("ESP_Cliente_01")) {
      Serial.println("Conectado al broker MQTT");

      if (client.subscribe(mqtt_topic_control)) {
        Serial.println("Suscrito al topico de control");
      } else {
        Serial.println("Error de suscripcion");
        client.disconnect();
      }

    } else {
      Serial.print("Error MQTT: ");
      Serial.println(client.state());
    }
  }
}

void publicarSensores(const EstadoMQTT &e) {
  JsonDocument doc;

  doc["dispositivo"] = "esp32";
  doc["luz"] = e.luz;
  doc["agua"] = e.agua;
  doc["aguaPorcentaje"] = e.porcentaje;
  doc["vibracion"] = e.vibracion;

  char buffer[256];

  if (measureJson(doc) >= sizeof(buffer)) {
    return;
  }

  serializeJson(doc, buffer, sizeof(buffer));

  if (client.publish(mqtt_topic_sensores, buffer)) {
    Serial.println("Sensores enviados:");
    Serial.println(buffer);
  } else {
    Serial.println("Error al publicar sensores");
  }
}

void publicarActuadores(const EstadoMQTT &e) {
  JsonDocument doc;

  doc["dispositivo"] = "esp32";
  doc["leds"] = e.leds;
  doc["bomba"] = e.bomba;
  doc["motor"] = e.motor;
  doc["compuerta"] = e.compuerta;
  doc["sirena"] = e.sirena;
  doc["automatico"] = e.automatico;

  char buffer[256];

  if (measureJson(doc) >= sizeof(buffer)) {
    return;
  }

  serializeJson(doc, buffer, sizeof(buffer));

  if (client.publish(mqtt_topic_actuadores, buffer)) {
    Serial.println("Actuadores enviados:");
    Serial.println(buffer);
  } else {
    Serial.println("Error al publicar actuadores");
  }
}

void publicarMQTT(const EstadoMQTT &e) {
  publicarSensores(e);
  publicarActuadores(e);
}

// MQTT en una tarea independiente. La cola evita compartir variables sin proteccion.
void tareaMQTT(void *parametro) {
  EstadoMQTT e;
  for (;;) {
    if (WiFi.status() == WL_CONNECTED) {
      if (!client.connected()) reconnect();
      if (client.connected()) {
        client.loop();
        if (millis() - ultimoEnvioMQTT >= intervaloMQTT &&
            xQueuePeek(colaMQTT, &e, 0) == pdTRUE) {
          ultimoEnvioMQTT = millis();
          publicarMQTT(e);
        }
      }
    }
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

// ========== CONFIGURAR WEB ==========

void configurarServidor() {

  // Pagina principal
  servidor.on("/", HTTP_GET, []() {

    servidor.send_P(
      200,
      "text/html",
      paginaWeb
    );

  });

  // Motor izquierda
  servidor.on("/motor/izquierda", HTTP_GET, []() {
    if (modoAutomatico) {
      servidor.send(409, "text/plain", "Cambiar primero a modo manual");
      return;
    }

    moverMotor(servoAbrir);

    servidor.send(200, "text/plain", "OK");

  });

  // Motor derecha
  servidor.on("/motor/derecha", HTTP_GET, []() {
    if (modoAutomatico) {
      servidor.send(409, "text/plain", "Cambiar primero a modo manual");
      return;
    }

    moverMotor(servoCerrar);

    servidor.send(200, "text/plain", "OK");

  });

  // Detener motor
  servidor.on("/motor/stop", HTTP_GET, []() {
    if (modoAutomatico) {
      servidor.send(409, "text/plain", "Cambiar primero a modo manual");
      return;
    }

    detenerMotor();

    servidor.send(200, "text/plain", "OK");

  });

  // Encender LEDs
  servidor.on("/led/on", HTTP_GET, []() {
    if (modoAutomatico) {
      servidor.send(409, "text/plain", "Cambiar primero a modo manual");
      return;
    }

    controlarLeds(true);

    servidor.send(200, "text/plain", "OK");

  });

  // Apagar LEDs
  servidor.on("/led/off", HTTP_GET, []() {
    if (modoAutomatico) {
      servidor.send(409, "text/plain", "Cambiar primero a modo manual");
      return;
    }

    controlarLeds(false);

    servidor.send(200, "text/plain", "OK");

  });

  // Encender bomba
  servidor.on("/bomba/on", HTTP_GET, []() {
    if (modoAutomatico) {
      servidor.send(409, "text/plain", "Cambiar primero a modo manual");
      return;
    }

    controlarBomba(true);

    servidor.send(200, "text/plain", "OK");

  });

  // Apagar bomba
  servidor.on("/bomba/off", HTTP_GET, []() {
    if (modoAutomatico) {
      servidor.send(409, "text/plain", "Cambiar primero a modo manual");
      return;
    }

    controlarBomba(false);

    servidor.send(200, "text/plain", "OK");

  });

  servidor.on("/modo/manual", HTTP_GET, []() {
    detenerMotor();
    controlarBomba(false);
    modoAutomatico = false;
    servidor.send(200, "text/plain", "Manual");
  });
  servidor.on("/modo/auto", HTTP_GET, []() {
    detenerMotor();
    controlarBomba(false);
    compuertaAbierta = false; // El usuario confirma cierre fisico
    modoAutomatico = true;
    servidor.send(200, "text/plain", "Automatico");
  });

  

  // Estado de sensores
  servidor.on("/estado", HTTP_GET, []() {

    JsonDocument doc;
    doc["luz"] = luz;
    doc["agua"] = agua;
    doc["aguaPorcentaje"] = aguaPorcentaje;
    doc["vibracion"] = vibracion;
    doc["leds"] = ledsEncendidos;
    doc["bomba"] = bombaEncendida;
    doc["motor"] = motorGirando;
    doc["compuerta"] = compuertaAbierta;
    doc["sirena"] = sirenaActiva;
    doc["automatico"] = modoAutomatico;
    String json;
    serializeJson(doc, json);
    servidor.send(200, "application/json", json);

  });

  servidor.begin();

  Serial.println("Servidor web iniciado");
}

void ejecutarOrdenesMQTT() {

    if (colaOrdenes == nullptr) return;

    OrdenMQTT orden;

    while (xQueueReceive(colaOrdenes, &orden, 0) == pdTRUE) {

      if (orden == MODO_MANUAL) {
        detenerMotor();
        controlarBomba(false);
        modoAutomatico = false;
        continue;
      }

      if (orden == MODO_AUTO) {
        detenerMotor();
        controlarBomba(false);
        compuertaAbierta = false;
        modoAutomatico = true;
        continue;
      }

      // Los mandos manuales no actuan en modo automatico
      if (modoAutomatico) {
        Serial.println("Orden rechazada: modo automatico");
        continue;
      }

      switch (orden) {

        case LED_ON:
          controlarLeds(true);
          break;

        case LED_OFF:
          controlarLeds(false);
          break;

        case BOMBA_ON:
          controlarBomba(true);
          break;

        case BOMBA_OFF:
          controlarBomba(false);
          break;

        case MOTOR_IZQUIERDA:
          moverMotor(servoAbrir);
          break;

        case MOTOR_DERECHA:
          moverMotor(servoCerrar);
          break;

        case MOTOR_STOP:
          detenerMotor();
          break;

        default:
          break;
      }
    }
  }

// ========== SETUP ==========

void setup() {

  Serial.begin(115200);

  // Salidas
  pinMode(led1, OUTPUT);
  pinMode(led2, OUTPUT);
  pinMode(pinBuzzer, OUTPUT);
  pinMode(pinBomba, OUTPUT);

  // Estados iniciales
  digitalWrite(led1, LOW);
  digitalWrite(led2, LOW);
  digitalWrite(pinBuzzer, LOW);
  digitalWrite(pinBomba, HIGH);

  // Entradas
  pinMode(pinVibracion, INPUT);

  analogReadResolution(12);

  // Servo
  servoAgua.setPeriodHertz(50);
  servoAgua.attach(pinServo, 1000, 2000);
  servoAgua.writeMicroseconds(servoParado);

  // Conexion WiFi
  conectarWiFi();

  // Configuracion MQTT
  client.setServer(mqtt_server, 1883);
  client.setBufferSize(512);
  client.setSocketTimeout(1);

  client.setCallback(callback);


  // Permitir el primer intento inmediatamente
  ultimaReconexionMQTT = millis() - intervaloReconexion;

  // OTA
  iniciarOTA();

  // Servidor web
  configurarServidor();
  colaMQTT = xQueueCreate(1, sizeof(EstadoMQTT));
  colaOrdenes = xQueueCreate(10, sizeof(OrdenMQTT));
  if (colaMQTT != nullptr) {
    if (xTaskCreate(tareaMQTT, "MQTT", 6144, nullptr, 1, nullptr) != pdPASS) {
      vQueueDelete(colaMQTT);
      colaMQTT = nullptr;
      Serial.println("No se pudo iniciar tarea MQTT");
    }
  } else {
    Serial.println("No se pudo crear cola MQTT");
  }

  Serial.println("====================");
  Serial.println("SISTEMA INICIADO");
  Serial.println("====================");

  Serial.print("Direccion IP: ");
  Serial.println(WiFi.localIP());
}

// ========== LOOP ==========

void loop() {


  ejecutarOrdenesMQTT();

  unsigned long ahora = millis();
  // Comprobar parada antes de atender la red.
  if (motorGirando && ahora - ultimaOrdenMotor >=
      (modoAutomatico ? tiempoCompuerta : tiempoSeguridad)) {
    detenerMotor();
  }

  luz = analogRead(pinLDR);
  vibracion = digitalRead(pinVibracion);
  agua = analogRead(pinAgua);
  aguaPorcentaje = constrain(100.0f * (agua - nivelBajo) /
                            (nivelAlto - nivelBajo), 0.0f, 100.0f);
  actualizarAutomatismos(ahora);

  // Enviar una copia consistente de los estados a la tarea MQTT.
  if (colaMQTT != nullptr) {
    EstadoMQTT e = {luz, agua, vibracion, aguaPorcentaje,
      ledsEncendidos, bombaEncendida, motorGirando,
      compuertaAbierta, sirenaActiva, modoAutomatico};
    xQueueOverwrite(colaMQTT, &e);
  }

  // No atender HTTP/OTA durante el pulso automatico de 200 ms.
  // En modo manual se necesita HTTP para recibir las ordenes de parada.
  if (!motorGirando || !modoAutomatico) {
    gestionarOTA();
    servidor.handleClient();
  }

  if (!motorGirando && ahora - ultimoMonitor >= 1000) {
    ultimoMonitor = ahora;
    Serial.printf("LUZ: %d | AGUA: %d (%.1f%%) | VIB: %d | LEDS: %s | BOMBA: %s | SIRENA: %s | MODO: %s\n",
      luz, agua, aguaPorcentaje, vibracion,
      ledsEncendidos ? "ON" : "OFF", bombaEncendida ? "ON" : "OFF",
      sirenaActiva ? "ON" : "OFF", modoAutomatico ? "AUTO" : "MANUAL");
  }
  delay(2);
}

