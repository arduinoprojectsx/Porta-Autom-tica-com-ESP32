#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>

// ===== WIFI =====
const char* ssid = "ZAP-1A83";
const char* password = "YPUY7TJ4RB";

// ===== PINOS =====
#define PINO_HIGH 15
#define PINO_SERVO 2

Servo servo;
WebServer server(80);

bool portaAberta = false;

// ===== INTERFACE WEB =====
const char pagina[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Smart Door Control</title>

<style>
* {
  margin: 0;
  padding: 0;
  box-sizing: border-box;
}

body {
  font-family: Arial, sans-serif;
  background: #080d18;
  color: white;
  min-height: 100vh;
  display: flex;
  align-items: center;
  justify-content: center;
  padding: 20px;
}

.container {
  width: 100%;
  max-width: 440px;
  background: #111a2b;
  border: 1px solid #26334a;
  border-radius: 25px;
  padding: 28px;
  text-align: center;
  box-shadow: 0 20px 60px #0008;
}

.logo {
  font-size: 35px;
  margin-bottom: 10px;
}

h1 {
  font-size: 25px;
  margin-bottom: 8px;
}

.subtitle {
  color: #8795aa;
  font-size: 13px;
}

.status {
  margin: 25px auto;
  padding: 13px;
  border-radius: 12px;
  background: #17243a;
  color: #ffb84d;
  font-weight: bold;
}

.status.open {
  color: #36e69b;
}

.door-area {
  height: 230px;
  display: flex;
  align-items: center;
  justify-content: center;
  perspective: 800px;
  margin: 15px 0;
}

.door-frame {
  width: 145px;
  height: 205px;
  background: #26344b;
  border: 8px solid #52627b;
  border-bottom: 0;
  position: relative;
  perspective: 700px;
  overflow: visible;
}

.door {
  width: 100%;
  height: 100%;
  background: linear-gradient(135deg,#2563eb,#102e68);
  border: 2px solid #6594ef;
  position: absolute;
  top: 0;
  left: 0;
  transform-origin: left center;
  transition: transform 1.3s cubic-bezier(.2,.8,.2,1);
  display: flex;
  align-items: center;
  justify-content: flex-end;
  padding-right: 13px;
  z-index: 2;
}

.door.open {
  transform: rotateY(-105deg);
}

.handle {
  width: 10px;
  height: 10px;
  background: #ffd166;
  border-radius: 50%;
  box-shadow: 0 0 10px #ffd166;
}

.door-lines {
  position: absolute;
  inset: 12px;
  border: 1px solid #ffffff35;
}

.controls {
  display: grid;
  grid-template-columns: 1fr 1fr;
  gap: 13px;
  margin-top: 25px;
}

button {
  border: none;
  border-radius: 13px;
  padding: 17px 8px;
  font-size: 14px;
  font-weight: bold;
  cursor: pointer;
  transition: .2s;
  color: white;
}

button:hover {
  transform: translateY(-3px);
  filter: brightness(1.15);
}

button:active {
  transform: scale(.96);
}

.open-btn {
  background: linear-gradient(135deg,#00c982,#008c62);
}

.close-btn {
  background: linear-gradient(135deg,#ef476f,#b51f49);
}

button:disabled {
  opacity: .5;
  cursor: wait;
}

.footer {
  margin-top: 25px;
  color: #66758d;
  font-size: 11px;
}

.connection {
  margin-top: 15px;
  font-size: 12px;
  color: #36e69b;
}
</style>
</head>

<body>

<div class="container">

  <div class="logo">🚪</div>

  <h1>Smart Door Control</h1>
  <p class="subtitle">Sistema inteligente de controlo de acesso</p>

  <div class="status" id="status">
    ● PORTA FECHADA
  </div>

  <div class="door-area">
    <div class="door-frame">
      <div class="door" id="door">
        <div class="door-lines"></div>
        <div class="handle"></div>
      </div>
    </div>
  </div>

  <div class="controls">

    <button class="open-btn" onclick="controlar('abrir')">
      ↗ ABRIR PORTA
    </button>

    <button class="close-btn" onclick="controlar('fechar')">
      ↙ FECHAR PORTA
    </button>

  </div>

  <div class="connection">
    ● ESP32 conectado
  </div>

  <div class="footer">
    SMART HOME SYSTEM · ESP32
  </div>

</div>

<script>

let ocupada = false;

async function controlar(acao) {

  if (ocupada) return;

  ocupada = true;

  const botoes = document.querySelectorAll("button");
  botoes.forEach(b => b.disabled = true);

  const door = document.getElementById("door");
  const status = document.getElementById("status");

  status.className = "status";
  status.innerText = "● A PROCESSAR...";

  try {

    const resposta = await fetch("/" + acao);

    if (!resposta.ok) throw new Error("Erro no ESP32");

    const resultado = await resposta.text();

    if (acao === "abrir") {

      door.classList.add("open");
      status.className = "status open";
      status.innerText = "● PORTA ABERTA";

    } else {

      door.classList.remove("open");
      status.className = "status";
      status.innerText = "● PORTA FECHADA";

    }

  } catch (erro) {

    status.innerText = "● ERRO DE CONEXÃO";
    status.className = "status";

  }

  botoes.forEach(b => b.disabled = false);
  ocupada = false;
}

</script>

</body>
</html>
)rawliteral";

// ===== ABRIR PORTA =====
void abrirPorta() {

  servo.write(0);
  portaAberta = true;

  server.send(200, "text/plain", "Porta aberta");
}

// ===== FECHAR PORTA =====
void fecharPorta() {

  servo.write(90);
  portaAberta = false;

  server.send(200, "text/plain", "Porta fechada");
}

// ===== SETUP =====
void setup() {

  Serial.begin(115200);

  pinMode(PINO_HIGH, OUTPUT);
  digitalWrite(PINO_HIGH, HIGH);

  servo.setPeriodHertz(50);
  servo.attach(PINO_SERVO, 500, 2400);

  // Estado inicial: fechada
  servo.write(90);

  WiFi.begin(ssid, password);

  Serial.print("A ligar ao WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi conectado!");

  Serial.print("IP da interface: ");
  Serial.println(WiFi.localIP());

  server.on("/", []() {
    server.send_P(200, "text/html", pagina);
  });

  server.on("/abrir", abrirPorta);
  server.on("/fechar", fecharPorta);

  server.begin();

  Serial.println("Servidor web iniciado!");
}

// ===== LOOP =====
void loop() {

  server.handleClient();

  // GPIO 15 permanece HIGH
  digitalWrite(PINO_HIGH, HIGH);
}

