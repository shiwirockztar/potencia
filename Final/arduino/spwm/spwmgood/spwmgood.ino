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
  pagina.reserve(7200);
  pagina += R"HTML(<!doctype html><html lang="es"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="theme-color" content="#0b1220">
<title>SPWM Control | ESP32</title>
<style>
:root{color-scheme:dark;--bg:#0b1220;--panel:#111c2e;--line:#22314a;--muted:#91a1b8;--text:#edf4ff;--cyan:#34d5e8;--violet:#a78bfa;--green:#43d9a3}
*{box-sizing:border-box}body{margin:0;background:radial-gradient(ellipse at 50% -15%,#1b3450 0,transparent 55%),var(--bg);color:var(--text);font:15px/1.5 system-ui,-apple-system,"Segoe UI",sans-serif}
.wrap{width:min(100% - 32px,880px);margin:38px auto 50px}.top{display:flex;align-items:center;justify-content:space-between;margin-bottom:22px}
.brand{display:flex;align-items:center;gap:12px}.logo{width:42px;height:42px;border-radius:13px;background:#13394a;color:var(--cyan);display:grid;place-items:center;font-size:21px;font-weight:800}
.eyebrow{margin:0;color:var(--muted);font-size:11px;font-weight:700;letter-spacing:.14em;text-transform:uppercase}.brand h1{font-size:19px;line-height:1.2;margin:2px 0 0}
.status{display:flex;align-items:center;gap:8px;color:#b8c8da;font-size:12px;background:#111c2e;border:1px solid var(--line);border-radius:99px;padding:7px 11px}.dot{width:8px;height:8px;border-radius:50%;background:var(--green);box-shadow:0 0 12px #43d9a388}
.card{background:linear-gradient(145deg,#142137,#101a2b);border:1px solid var(--line);border-radius:19px;padding:clamp(18px,4vw,27px);box-shadow:0 18px 50px #0002;margin-bottom:17px}
.section-head{display:flex;align-items:flex-start;justify-content:space-between;gap:12px;margin-bottom:20px}.section-head h2{font-size:17px;margin:0 0 3px}.sub{color:var(--muted);font-size:12px;margin:0}
.pill{white-space:nowrap;color:#c5b7ff;border:1px solid #554b82;background:#30295255;padding:5px 9px;border-radius:99px;font-size:11px}
.chartbox{border:1px solid #263650;border-radius:13px;background:#0b1423;overflow:hidden;padding:7px}
canvas{display:block;width:100%;height:245px}.legend{display:flex;gap:18px;flex-wrap:wrap;padding:9px 5px 2px;color:#aab8ca;font-size:11px}.legend span{display:flex;align-items:center;gap:7px}.swatch{width:17px;height:3px;border-radius:2px;background:var(--violet)}.swatch.carrier{background:#65748b}.swatch.pwm{background:var(--cyan)}
.chart-note{font-size:11px;color:var(--muted);margin:12px 2px 0}
.metrics{display:grid;grid-template-columns:repeat(3,1fr);gap:10px;margin-top:16px}.metric{border:1px solid var(--line);border-radius:12px;padding:12px 14px;background:#0e1929}.metric label{display:block;color:var(--muted);font-size:11px}.metric strong{font-size:19px;letter-spacing:-.03em}.metric small{font-size:11px;color:var(--muted);font-weight:500}
.controls{display:grid;grid-template-columns:1fr 1fr;gap:16px}.control{min-width:0}.control label{display:block;color:#c8d4e4;font-size:12px;font-weight:600;margin-bottom:8px}.number-wrap{position:relative}.number-wrap input{width:100%;height:45px;padding:0 48px 0 12px;border:1px solid #30415b;border-radius:10px;background:#0b1423;color:var(--text);font:600 16px system-ui,sans-serif;outline:none}.number-wrap input:focus{border-color:var(--cyan);box-shadow:0 0 0 3px #34d5e822}.unit{position:absolute;right:13px;top:11px;color:var(--muted);font-size:12px}
input[type=range]{width:100%;margin:12px 0 0;accent-color:var(--cyan)}.range-ends{display:flex;justify-content:space-between;color:#71829a;font-size:10px;margin-top:-5px}
.actions{display:flex;align-items:center;gap:14px;margin-top:21px}.button{border:0;border-radius:10px;background:linear-gradient(100deg,#16b9d1,#38d5c1);color:#08202b;font-weight:800;padding:12px 18px;font-size:13px;cursor:pointer;box-shadow:0 7px 20px #20c9d12b;transition:transform .15s,filter .15s}.button:hover{filter:brightness(1.08);transform:translateY(-1px)}.button:disabled{opacity:.55;cursor:wait;transform:none}.message{font-size:12px;color:var(--green);min-height:18px}.message.error{color:#ff9292}
.foot{display:flex;justify-content:space-between;gap:12px;flex-wrap:wrap;color:#71829a;font-size:11px;padding:2px 4px}.foot strong{color:#aab8ca;font-weight:600}
@media(max-width:560px){.wrap{margin:22px auto 34px}.top{margin-bottom:16px}.status{font-size:0;padding:9px}.status .dot{width:9px;height:9px}.controls{grid-template-columns:1fr;gap:14px}.metrics{gap:7px}.metric{padding:10px}.metric strong{font-size:17px}.metric label{font-size:10px}.section-head{margin-bottom:14px}canvas{height:220px}.button{width:100%}.actions{display:block}.message{margin-top:8px}}
</style></head><body><main class="wrap">
<header class="top"><div class="brand"><div class="logo">S</div><div><p class="eyebrow">ESP32 · Generador de señal</p><h1>SPWM Control</h1></div></div><div class="status"><i class="dot"></i> Punto de acceso activo</div></header>
<section class="card"><div class="section-head"><div><h2>Vista de la señal</h2><p class="sub">Referencia senoidal y salida SPWM</p></div><span class="pill">VISTA PREVIA</span></div>
<div class="chartbox"><canvas id="wave" role="img" aria-label="Gráfica conceptual de referencia senoidal y señal SPWM"></canvas><div class="legend"><span><i class="swatch"></i>Referencia senoidal</span><span><i class="swatch carrier"></i>Portadora triangular</span><span><i class="swatch pwm"></i>Salida SPWM</span></div></div>
<p class="chart-note">Vista previa animada de 2 periodos; la senoide se desplaza lentamente y la portadora de 20 kHz está comprimida. Aplica los parámetros para actualizar las salidas.</p>
<div class="metrics"><div class="metric"><label>Frecuencia fundamental</label><strong id="freqReadout">)HTML";
  pagina += String(frecuenciaActual, 1);
  pagina += R"HTML( <small>Hz</small></strong></div><div class="metric"><label>Índice de modulación</label><strong id="ampReadout">)HTML";
  pagina += String(amplitudActual, 1);
  pagina += R"HTML( <small>%</small></strong></div><div class="metric"><label>Frecuencia portadora</label><strong>20 <small>kHz</small></strong></div></div></section>
<section class="card"><div class="section-head"><div><h2>Parámetros de salida</h2><p class="sub">Ajusta los valores y aplica los cambios al ESP32.</p></div></div>
<form id="settings" action="/set" method="post"><div class="controls"><div class="control"><label for="frequency">Frecuencia fundamental</label><div class="number-wrap"><input id="frequency" name="frequency" type="number" min="1" max="400" step="0.1" required value=")HTML";
  pagina += String(frecuenciaActual, 1);
  pagina += R"HTML("><span class="unit">Hz</span></div><input id="frequencyRange" type="range" min="1" max="400" step="0.1" value=")HTML";
  pagina += String(frecuenciaActual, 1);
  pagina += R"HTML(" aria-label="Ajustar frecuencia"><div class="range-ends"><span>1 Hz</span><span>400 Hz</span></div></div>
<div class="control"><label for="amplitude">Amplitud</label><div class="number-wrap"><input id="amplitude" name="amplitude" type="number" min="0" max="100" step="0.1" required value=")HTML";
  pagina += String(amplitudActual, 1);
  pagina += R"HTML("><span class="unit">%</span></div><input id="amplitudeRange" type="range" min="0" max="100" step="0.1" value=")HTML";
  pagina += String(amplitudActual, 1);
  pagina += R"HTML(" aria-label="Ajustar amplitud"><div class="range-ends"><span>0 %</span><span>100 %</span></div></div></div>
<div class="actions"><button id="apply" class="button" type="submit">Aplicar parámetros</button><span id="message" class="message" role="status">Listo para actualizar.</span></div></form></section>
<footer class="foot"><span>Los cambios también se sincronizan desde el puerto serial.</span><span>Salidas <strong>GPIO 25</strong> · <strong>GPIO 26 invertida</strong></span></footer></main>
<script>
const canvas=document.getElementById('wave'),ctx=canvas.getContext('2d');
const frequency=document.getElementById('frequency'),amplitude=document.getElementById('amplitude');
const frequencyRange=document.getElementById('frequencyRange'),amplitudeRange=document.getElementById('amplitudeRange');
const message=document.getElementById('message'),applyButton=document.getElementById('apply');
let hasUnappliedChanges=false;
let wavePhase=0,lastAnimationTime=0;
let lastKnownState=null;
function drawWave(){
 const box=canvas.getBoundingClientRect(),dpr=window.devicePixelRatio||1;
 if(!box.width||!box.height)return;
 const canvasWidth=Math.round(box.width*dpr),canvasHeight=Math.round(box.height*dpr);
 if(canvas.width!==canvasWidth||canvas.height!==canvasHeight){canvas.width=canvasWidth;canvas.height=canvasHeight}
 ctx.setTransform(dpr,0,0,dpr,0,0);
 const w=box.width,h=box.height,left=49,right=w-12,top=20,mid=93,pwmTop=166,pwmBottom=h-26,plotW=right-left;
 const amp=Math.max(0,Math.min(100,parseFloat(amplitude.value)||0))/100;
 const freq=Math.max(1,parseFloat(frequency.value)||1);
 ctx.clearRect(0,0,w,h);
 ctx.font='10px system-ui';ctx.textBaseline='middle';
 for(let i=0;i<5;i++){const y=top+i*(pwmTop-top)/4;ctx.strokeStyle='#1d2b40';ctx.lineWidth=1;ctx.beginPath();ctx.moveTo(left,y);ctx.lineTo(right,y);ctx.stroke()}
 ctx.fillStyle='#8495ad';ctx.textAlign='right';ctx.fillText('+1',left-9,top);ctx.fillText('0',left-9,mid);ctx.fillText('-1',left-9,pwmTop);
 ctx.textAlign='left';ctx.fillStyle='#9aa9bd';ctx.fillText('SPWM',8,pwmBottom-5);
 ctx.fillStyle='#66778e';ctx.textAlign='left';ctx.fillText('0 ms',left,h-9);ctx.textAlign='center';ctx.fillText(`${(1000/freq).toFixed(1)} ms`,left+plotW/2,h-9);ctx.textAlign='right';ctx.fillText(`${(2000/freq).toFixed(1)} ms`,right,h-9);
 const yScale=(pwmTop-top)/2;
 ctx.beginPath();
 const points=Math.max(500,Math.round(plotW*2));
 for(let i=0;i<=points;i++){const x=i/points,signal=amp*Math.sin(4*Math.PI*x+wavePhase),y=mid-signal*yScale;const px=left+x*plotW;if(i===0)ctx.moveTo(px,y);else ctx.lineTo(px,y)}
 ctx.strokeStyle='#a78bfa';ctx.lineWidth=2;ctx.stroke();
 ctx.beginPath();
 for(let i=0;i<=points;i++){const x=i/points,cycle=(x*48)%1,carrier=1-4*Math.abs(cycle-.5),y=mid-carrier*yScale;const px=left+x*plotW;if(i===0)ctx.moveTo(px,y);else ctx.lineTo(px,y)}
 ctx.strokeStyle='#63738a';ctx.lineWidth=1;ctx.stroke();
 ctx.strokeStyle='#34d5e8';ctx.lineWidth=2;ctx.beginPath();
 let wasHigh=false;
 for(let i=0;i<=points;i++){const x=i/points,signal=amp*Math.sin(4*Math.PI*x+wavePhase),cycle=(x*48)%1,carrier=1-4*Math.abs(cycle-.5),high=signal>=carrier,px=left+x*plotW,y=high?pwmTop+8:pwmBottom-5;if(i===0)ctx.moveTo(px,y);else{if(high!==wasHigh)ctx.lineTo(px,high?pwmTop+8:pwmBottom-5);ctx.lineTo(px,y)}wasHigh=high}
 ctx.stroke();
 document.getElementById('freqReadout').innerHTML=`${(parseFloat(frequency.value)||0).toFixed(1)} <small>Hz</small>`;
 document.getElementById('ampReadout').innerHTML=`${(amp*100).toFixed(1)} <small>%</small>`;
}
function animateWave(timestamp){if(lastAnimationTime){wavePhase=(wavePhase+Math.min(timestamp-lastAnimationTime,50)*0.001*1.4)%(2*Math.PI);drawWave()}lastAnimationTime=timestamp;requestAnimationFrame(animateWave)}
function syncInputs(source,target){hasUnappliedChanges=true;target.value=source.value;message.className='message';message.textContent='Cambios pendientes de aplicar.';drawWave()}
frequency.addEventListener('input',()=>syncInputs(frequency,frequencyRange));
amplitude.addEventListener('input',()=>syncInputs(amplitude,amplitudeRange));
frequencyRange.addEventListener('input',()=>syncInputs(frequencyRange,frequency));
amplitudeRange.addEventListener('input',()=>syncInputs(amplitudeRange,amplitude));
window.addEventListener('resize',drawWave);
document.getElementById('settings').addEventListener('submit',async event=>{
 event.preventDefault();message.className='message';message.textContent='Aplicando cambios…';applyButton.disabled=true;
 try{const data=new URLSearchParams(new FormData(event.currentTarget));data.set('_ajax','1');const response=await fetch('/set',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:data,cache:'no-store'});const result=await response.json();if(!response.ok)throw new Error(result.error||'No se pudieron aplicar los valores.');frequency.value=result.frequency;frequencyRange.value=result.frequency;amplitude.value=result.amplitude;amplitudeRange.value=result.amplitude;lastKnownState={frequency:Number(result.frequency),amplitude:Number(result.amplitude)};hasUnappliedChanges=false;message.textContent='Parámetros aplicados correctamente.';drawWave()}
 catch(error){message.className='message error';message.textContent=error.message||'Error de conexión con el ESP32.'}
 finally{applyButton.disabled=false}
});
async function refreshState(){if(hasUnappliedChanges)return;try{const response=await fetch('/state',{cache:'no-store'});if(!response.ok)return;const state=await response.json();if(hasUnappliedChanges)return;const changed=[];if(lastKnownState){if(Number(state.frequency)!==lastKnownState.frequency)changed.push(`frecuencia a ${Number(state.frequency).toFixed(1)} Hz`);if(Number(state.amplitude)!==lastKnownState.amplitude)changed.push(`amplitud a ${Number(state.amplitude).toFixed(1)} %`)}lastKnownState={frequency:Number(state.frequency),amplitude:Number(state.amplitude)};frequency.value=state.frequency;frequencyRange.value=state.frequency;amplitude.value=state.amplitude;amplitudeRange.value=state.amplitude;if(changed.length){message.className='message';message.textContent=`Actualización desde el monitor serial: ${changed.join(' y ')}.`}drawWave()}catch(error){if(!hasUnappliedChanges){message.className='message error';message.textContent='Sin comunicación con el ESP32.'}}}
drawWave();refreshState();setInterval(refreshState,1500);requestAnimationFrame(animateWave);
</script></body></html>)HTML";

  if (mensaje.length() > 0) {
    pagina.replace("Listo para actualizar.", mensaje);
  }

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
      const bool solicitudAjax = servidor.hasArg("_ajax");

      if (!leerNumero("frequency", nuevaFrecuencia) ||
          !leerNumero("amplitude", nuevaAmplitud) ||
          nuevaFrecuencia < 1.0f || nuevaFrecuencia > 400.0f ||
          nuevaAmplitud < 0.0f || nuevaAmplitud > 100.0f) {
        if (solicitudAjax) {
          servidor.send(400, "application/json; charset=utf-8",
                        "{\"error\":\"Valores invalidos. Revisa frecuencia y amplitud.\"}");
          return;
        }
        servidor.send(400, "text/html; charset=utf-8",
                      construirPagina("Valores invalidos. Usa frecuencia de 1 a 400 Hz y amplitud de 0 a 100 %."));
        return;
      }

      portENTER_CRITICAL(&parametrosMux);
      fSeno = nuevaFrecuencia;
      m = nuevaAmplitud / 100.0f;
      portEXIT_CRITICAL(&parametrosMux);

      Serial.println("Parametros actualizados desde la interfaz web:");
      Serial.print("Frecuencia: ");
      Serial.print(nuevaFrecuencia, 1);
      Serial.println(" Hz");
      Serial.print("Amplitud: ");
      Serial.print(nuevaAmplitud, 1);
      Serial.println(" %");

      if (solicitudAjax) {
        String respuesta = "{\"frequency\":" + String(nuevaFrecuencia, 1) +
                           ",\"amplitude\":" + String(nuevaAmplitud, 1) + "}";
        servidor.send(200, "application/json; charset=utf-8", respuesta);
        return;
      }
      servidor.send(200, "text/html; charset=utf-8",
                    construirPagina("Salidas actualizadas."));
    });

    servidor.on("/state", HTTP_GET, []() {
      float frecuenciaActual;
      float amplitudActual;
      portENTER_CRITICAL(&parametrosMux);
      frecuenciaActual = fSeno;
      amplitudActual = m * 100.0f;
      portEXIT_CRITICAL(&parametrosMux);

      String respuesta = "{\"frequency\":" + String(frecuenciaActual, 1) +
                         ",\"amplitude\":" + String(amplitudActual, 1) + "}";
      servidor.sendHeader("Cache-Control", "no-store");
      servidor.send(200, "application/json; charset=utf-8", respuesta);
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