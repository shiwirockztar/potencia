#include <Arduino.h>
#include <math.h>

// Pines de salida
const uint8_t PIN_NORMAL = 25;
const uint8_t PIN_INVERTIDO = 26;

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

void procesarComando(String cmd) {

  cmd.trim();
  cmd.toUpperCase();

  if (cmd.length() < 2) return;

  char tipo = cmd.charAt(0);
  float valor = cmd.substring(1).toFloat();

  switch (tipo) {

    case 'F':

      fSeno = constrain(valor, 1.0f, 400.0f);

      Serial.print("Nueva frecuencia: ");
      Serial.print(fSeno);
      Serial.println(" Hz");

      break;

    case 'M':

      m = constrain(valor, 0.0f, 100.0f) / 100.0f;

      Serial.print("Nueva amplitud: ");
      Serial.print(m * 100.0);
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

  tiempoAnterior = micros();

  Serial.println("===== GENERADOR SPWM =====");
  Serial.println("F1 a F400: Frecuencia en Hz");
  Serial.println("M0 a M100: Amplitud en %");
  Serial.println("Frecuencia inicial: 60 Hz");
  Serial.println("Amplitud inicial: 80 %");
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

    // Incremento de fase
    fase += 2.0f * PI * fSeno * dt / 1000000.0f;

    // Mantener la fase entre 0 y 2PI
    if (fase >= 2.0f * PI) {

      fase = fmodf(fase, 2.0f * PI);
    }

    // Calculo de la senoidal
    float seno = sinf(fase);

    // Calculo del ciclo de trabajo
    int duty = roundf(
      (PWM_MAX / 2.0f) * (1.0f + m * seno)
    );

    duty = constrain(duty, 0, PWM_MAX);

    // Actualizacion de las salidas
    ledcWrite(PIN_NORMAL, duty);
    ledcWrite(PIN_INVERTIDO, duty);
  }
}