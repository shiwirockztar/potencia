#include <Arduino.h>
#include <math.h>
#include <stdlib.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>

// Pines de salida
const uint8_t PIN_NORMAL = 25;
const uint8_t PIN_INVERTIDO = 26;

// Punto de acceso Wi-Fi
const char *AP_SSID = "SPWM-ESP32";
const char *AP_PASSWORD = "123456789";

// Configuracion PWM
const uint32_t PORTADORA = 20000;
const uint8_t RESOLUCION = 10;
const uint16_t PWM_MAX = 1023;

// Parametros de la senoidal
float fSeno = 60.0;
float m = 0.8;

// Control de fase
float fase = 0.0;

// Frecuencia de muestreo: 20 kHz
const uint32_t Ts = 50;
uint32_t tiempoAnterior = 0;

// Recepcion serial
String comando = "";

WebServer servidor(80);
DNSServer servidorDns;
portMUX_TYPE parametrosMux = portMUX_INITIALIZER_UNLOCKED;

String construirPagina(const String &mensaje = "") {
  float frecuenciaActual;
  float amplitudActual;

  portENTER_CRITICAL(&parametrosMux);
  frecuenciaActual = fSeno;
  amplitudActual = m * 100.0f;
  portEXIT_CRITICAL(&parametrosMux);

  String pagina;
  pagina.reserve(1200);
  pagina += F("<!doctype html><html lang='es'><head><meta charset='utf-8'>");
  pagina += F("<meta name='viewport' content='width=device-width, initial-scale=1'>");
  pagina += F("<title>Control SPWM</title><style>");
  pagina += F("body{font-family:Arial,sans-serif;max-width:420px;margin:2em auto;padding:0 1em}");
  pagina += F("label,input,button{display:block;width:100%;box-sizing:border-box;margin:.7em 0}");
  pagina += F("input,button{padding:.7em;font-size:1em}button{cursor:pointer}");
  pagina += F("</style></head><body><h1>Control SPWM</h1>");

  if (mensaje.length() > 0) {
    pagina += F("<p>");
    pagina += mensaje;
    pagina += F("</p>");
  }

  pagina += F("<form action='/set' method='post'>");
  pagina += F("<label for='frequency'>Frecuencia fundamental (Hz, 1-400)</label>");
  pagina += F("<input id='frequency' name='frequency' type='number' min='1' max='400' step='0.1' required value='");
  pagina += String(frecuenciaActual, 1);
  pagina += F("'>");
  pagina += F("<label for='amplitude'>Amplitud (%) (0-100)</label>");
  pagina += F("<input id='amplitude' name='amplitude' type='number' min='0' max='100' step='0.1' required value='");
  pagina += String(amplitudActual, 1);
  pagina += F("'>");
  pagina += F("<button type='submit'>Actualizar salidas</button></form></body></html>");

  return pagina;
}

bool leerNumero(const String &nombre, float &valor) {
  if (!servidor.hasArg(nombre)) {
    return false;
  }

  String texto = servidor.arg(nombre);
  texto.trim();
  if (texto.length() == 0) {
    return false;
  }

  char *fin;
  valor = strtof(texto.c_str(), &fin);
  return fin != texto.c_str() && *fin == '\0' && isfinite(valor);
}

void atenderServidor(void *parametro) {
  (void)parametro;
  while (true) {
    servidorDns.processNextRequest();
    servidor.handleClient();
    vTaskDelay(pdMS_TO_TICKS(1));
  }
}

void procesarComando(String cmd) {

  cmd.trim();
  cmd.toUpperCase();

  if (cmd.length() < 2) return;

  char tipo = cmd.charAt(0);
  float valor = cmd.substring(1).toFloat();

  switch (tipo) {

    case 'F':

      valor = constrain(valor, 1.0f, 400.0f);
      portENTER_CRITICAL(&parametrosMux);
      fSeno = valor;
      portEXIT_CRITICAL(&parametrosMux);

      Serial.print("Nueva frecuencia: ");
      Serial.print(valor);
      Serial.println(" Hz");

      break;

    case 'M':

      valor = constrain(valor, 0.0f, 100.0f);
      portENTER_CRITICAL(&parametrosMux);
      m = valor / 100.0f;
      portEXIT_CRITICAL(&parametrosMux);

      Serial.print("Nueva amplitud: ");
      Serial.print(valor);
      Serial.println(" %");

      break;

    default:

      Serial.println("Comando no valido");

      break;
  }
}

void setup() {

  Serial.begin(115200);

  ledcAttach(PIN_NORMAL, PORTADORA, RESOLUCION);
  ledcAttach(PIN_INVERTIDO, PORTADORA, RESOLUCION);

  ledcOutputInvert(PIN_INVERTIDO, true);

  WiFi.mode(WIFI_AP);
  if (WiFi.softAP(AP_SSID, AP_PASSWORD)) {
    servidorDns.start(53, "*", WiFi.softAPIP());

    servidor.on("/", HTTP_GET, []() {
      servidor.send(200, "text/html; charset=utf-8", construirPagina());
    });

    servidor.on("/set", HTTP_POST, []() {
      float nuevaFrecuencia;
      float nuevaAmplitud;

      if (!leerNumero("frequency", nuevaFrecuencia) ||
          !leerNumero("amplitude", nuevaAmplitud) ||
          nuevaFrecuencia < 1.0f || nuevaFrecuencia > 400.0f ||
          nuevaAmplitud < 0.0f || nuevaAmplitud > 100.0f) {
        servidor.send(400, "text/html; charset=utf-8",
                      construirPagina("Valores invalidos. Usa frecuencia de 1 a 400 Hz y amplitud de 0 a 100 %."));
        return;
      }

      portENTER_CRITICAL(&parametrosMux);
      fSeno = nuevaFrecuencia;
      m = nuevaAmplitud / 100.0f;
      portEXIT_CRITICAL(&parametrosMux);

      servidor.send(200, "text/html; charset=utf-8",
                    construirPagina("Salidas actualizadas."));
    });

    servidor.onNotFound([]() {
      // Las comprobaciones de portal cautivo usan rutas distintas de "/".
      // Mostrar la interfaz directamente tambien evita depender de redirects.
      servidor.send(200, "text/html; charset=utf-8", construirPagina());
    });
    servidor.begin();

    if (xTaskCreatePinnedToCore(atenderServidor, "servidorWeb", 8192, nullptr,
                                1, nullptr, 0) != pdPASS) {
      Serial.println("Error: no se pudo iniciar la tarea del servidor web");
    } else {
      Serial.print("Wi-Fi AP: ");
      Serial.println(AP_SSID);
      Serial.print("Interfaz: http://");
      Serial.println(WiFi.softAPIP());
      Serial.println("Usa http:// (no https://) si la pagina no se abre automaticamente.");
    }
  } else {
    Serial.println("Error: no se pudo iniciar el punto de acceso Wi-Fi");
  }

  tiempoAnterior = micros();

  Serial.println("===== GENERADOR SPWM =====");
  Serial.println("F1 a F400: Frecuencia en Hz");
  Serial.println("M0 a M100: Amplitud en %");
  Serial.println("Frecuencia inicial: 60 Hz");
  Serial.println("Amplitud inicial: 80 %");
  Serial.print("Contrasena Wi-Fi AP: ");
  Serial.println(AP_PASSWORD);
}

void loop() {

  // Lectura serial no bloqueante
  while (Serial.available() > 0) {

    char c = Serial.read();

    if (c == '\n' || c == '\r') {

      if (comando.length() > 0) {

        procesarComando(comando);
        comando = "";
      }

    } else {

      comando += c;
    }
  }

  // Generacion de la senoidal
  uint32_t ahora = micros();
  uint32_t dt = ahora - tiempoAnterior;

  if (dt >= Ts) {

    tiempoAnterior = ahora;

    float frecuenciaActual;
    float amplitudActual;
    portENTER_CRITICAL(&parametrosMux);
    frecuenciaActual = fSeno;
    amplitudActual = m;
    portEXIT_CRITICAL(&parametrosMux);

    // Incremento de fase
    fase += 2.0f * PI * frecuenciaActual * dt / 1000000.0f;

    // Mantener la fase entre 0 y 2PI
    if (fase >= 2.0f * PI) {

      fase = fmodf(fase, 2.0f * PI);
    }

    // Calculo de la senoidal
    float seno = sinf(fase);

    // Calculo del ciclo de trabajo
    int duty = roundf(
      (PWM_MAX / 2.0f) * (1.0f + amplitudActual * seno)
    );

    duty = constrain(duty, 0, PWM_MAX);

    // Actualizacion de las salidas
    ledcWrite(PIN_NORMAL, duty);
    ledcWrite(PIN_INVERTIDO, duty);
  }
}