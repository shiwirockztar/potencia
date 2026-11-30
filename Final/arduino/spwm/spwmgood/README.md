# Generador SPWM con control Wi-Fi

Este sketch para ESP32 genera dos salidas PWM complementarias y permite ajustar
la frecuencia fundamental y la amplitud desde un celular conectado al punto de
acceso Wi-Fi del propio ESP32. Tambien conserva el control por puerto serial.

## Antes de cargar el sketch

Se necesita una placa ESP32 y una version reciente del paquete **Arduino-ESP32**
que incluya las funciones `ledcAttach()` y `ledcOutputInvert()`. Las bibliotecas
`WiFi.h`, `WebServer.h` y `DNSServer.h` vienen con el paquete de ESP32; no es
necesario instalarlas por separado. La contrasena del punto de acceso debe tener
al menos 8 caracteres para que `WiFi.softAP()` pueda iniciar la red WPA2.

## Conexiones y senales

| GPIO ESP32 | Senal | Configuracion |
| ---: | --- | --- |
| 25 | PWM normal | Portadora de 20 kHz, resolucion de 10 bits |
| 26 | PWM invertida | Misma portadora y duty, con salida invertida por LEDC |

El programa no cambia los pines ni permite asignar otros desde la pagina web.
La salida invertida se configura con `ledcOutputInvert(PIN_INVERTIDO, true)`.
Conecta los GPIO solamente a entradas logicas adecuadas; no conectes el ESP32
directamente a compuertas de MOSFET ni a una etapa de potencia.

## Conexion al punto de acceso

1. Enciende el ESP32 y revisa el monitor serial a **115200 baudios**.
2. Con el AP iniciado, el monitor serial muestra el SSID y la direccion IP.
   La direccion por defecto suele ser `192.168.4.1`.
3. En el celular, conectate a la red cuyo nombre esta definido en `AP_SSID`
   (por defecto, `SPWM-ESP32`). Ingresa la contrasena configurada en
   `AP_PASSWORD`.
4. El telefono puede abrir automaticamente la pagina de configuracion al
   detectar el portal cautivo. Si no aparece, acepta permanecer conectado a la
   red sin Internet y escribe en el navegador la direccion que indica el
   monitor serial, incluyendo `http://` (por ejemplo,
   `http://192.168.4.1`). No uses `https://`.
5. Ajusta frecuencia y amplitud con los campos o deslizadores y pulsa
   **Aplicar parámetros**.

El ESP32 crea su propia red y no proporciona acceso a Internet. Para cambiar el
nombre o la contrasena, edita `AP_SSID` y `AP_PASSWORD` al inicio del archivo
`.ino`. La contrasena debe tener al menos 8 caracteres.

La pagina acepta:

| Parametro | Rango | Valor inicial |
| --- | ---: | ---: |
| Frecuencia fundamental | 1-400 Hz | 60 Hz |
| Amplitud | 0-100 % | 80 % |

Los valores se validan antes de aplicarse. Un envio incompleto, no numerico o
fuera de rango se rechaza y no reemplaza los parametros actuales.

La interfaz muestra una gráfica conceptual animada de la referencia senoidal,
la portadora triangular y la salida SPWM. La senoide se desplaza lentamente
para que el movimiento sea visible; esto es solo una animación de vista previa,
no una captura de medición de los GPIO. La gráfica también responde al mover
los controles; los valores aplicados se sincronizan con el ESP32 y se actualizan
cuando cambias la frecuencia o amplitud por el monitor serial. La portadora se
representa comprimida para que los pulsos puedan distinguirse en la pantalla.
Al detectar cambios hechos desde el monitor serial, la interfaz muestra un
aviso con los parametros actualizados y sus nuevos valores.

## Como se genera el SPWM

- La portadora LEDC se configura a `20 kHz` con una resolucion de 10 bits
  (`0` a `1023`).
- Cada vez que transcurren al menos `50 us`, el programa calcula el seno y
  actualiza el duty. El tiempo real transcurrido (`dt`) se usa para avanzar la
  fase segun la frecuencia seleccionada.
- La amplitud se convierte a una fraccion: por ejemplo, `80 %` se representa
  como `m = 0.8`.
- El duty se calcula con:

  ```text
  duty = round((1023 / 2) * (1 + m * sin(fase)))
  ```

- GPIO 25 entrega ese PWM; GPIO 26 entrega la version invertida mediante el
  hardware LEDC.

El portal cautivo responde las consultas DNS con la IP del ESP32 y muestra la
pagina de configuracion tambien para rutas HTTP desconocidas. La deteccion y
apertura automatica dependen del sistema operativo del telefono; el ESP32 no
puede forzarla en todos los dispositivos. El servidor DNS y HTTP se atienden en
una tarea separada, fijada al nucleo 0, para no procesar las solicitudes dentro
de `loop()`, donde se actualiza el PWM. Un bloqueo critico breve protege los
parametros compartidos entre esa tarea, el control serial y el ciclo de
generacion.

## Control serial

Tambien puedes enviar comandos desde el monitor serial a **115200 baudios**.
Termina cada comando con nueva linea:

| Comando | Accion | Ejemplo |
| --- | --- | --- |
| `F` seguido de una frecuencia | Ajusta la frecuencia a 1-400 Hz | `F60` |
| `M` seguido de una amplitud | Ajusta la amplitud a 0-100 % | `M80` |

El monitor informa el valor aplicado. Los comandos seriales y la pagina web
modifican los mismos parametros. Al aplicar cambios desde la pagina, el monitor
serial tambien muestra la frecuencia y amplitud recibidas.

## Diagnostico rapido

- **El AP no aparece:** revisa que `WiFi.softAP()` haya iniciado y que
  `AP_PASSWORD` tenga al menos 8 caracteres. El monitor serial informa si falla
  el inicio.
- **La pagina no se abre automaticamente:** confirma que el celular siga
  conectado al AP y abre la IP que aparece en el monitor serial. Algunos
  telefonos no muestran el portal cautivo automaticamente.
- **El cambio no se aplica:** usa frecuencia entre 1 y 400 Hz y amplitud entre
  0 y 100 %; comprueba que la interfaz confirme que los parámetros se
  aplicaron correctamente.

Antes de conectar una etapa de potencia, comprueba las senales de ambos GPIO
con un osciloscopio y verifica el comportamiento del driver, el aislamiento y
el tiempo muerto requerido por el circuito.
