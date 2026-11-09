#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <DNSServer.h>
#include <IRremoteESP8266.h>
#include <ir_Gree.h>

// ================= PINOS =================
const uint16_t kIrLed = 4;   // D2 - LED IR
const int blueLed = 2;       // D4 - LED Azul embutido
byte modo = 0;
// ================= WiFi =================
const char* ssid = "Gree-Ar-Control";
const char* password = "12345678";

IRGreeAC ac(kIrLed);
ESP8266WebServer server(80);
DNSServer dnsServer;

void setup() {
  Serial.begin(115200);
  
  pinMode(blueLed, OUTPUT);
  pinMode(5,INPUT);
  digitalWrite(blueLed, LOW);

  ac.begin();

  WiFi.softAP(ssid, password);
  Serial.print("IP: ");
  Serial.println(WiFi.softAPIP());

  dnsServer.start(53, "*", WiFi.softAPIP());

  server.on("/", handleRoot);
  server.on("/ligar", handleLigar);
  server.on("/desligar", handleDesligar);
  server.on("/temp", handleTemp);
  server.on("/modo", handleModo);
  server.onNotFound(handleRoot);

  server.begin();
  Serial.println("Sistema pronto!");
}

void loop() {
  dnsServer.processNextRequest();
  server.handleClient();
 
}

// ================= WEB =================
void handleRoot() {
  String html = R"=====(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Controle Gree</title>
  <style>
    body { font-family: Arial; text-align: center; background: #1e1e2f; color: white; margin:0; padding:20px;}
    h1 { color: #00ccff; }
    button { padding: 15px 25px; margin: 8px; font-size: 17px; border: none; border-radius: 10px; cursor: pointer; }
    .on { background:#4CAF50; color:white; }
    .off { background:#f44336; color:white; }
    .blue { background:#2196F3; color:white; }
  </style>
</head>
<body>
  <h1>🌡️ Ar Condicionado Gree</h1>
  
  <button class="on" onclick="ligar()">LIGAR</button>
  <button class="off" onclick="desligar()">DESLIGAR</button><br><br>

  <h2>Temperatura</h2>
  <button class="blue" onclick="setTemp(18)">18°C</button>
  <button class="blue" onclick="setTemp(20)">20°C</button>
  <button class="blue" onclick="setTemp(22)">22°C</button>
  <button class="blue" onclick="setTemp(24)">24°C</button>
  <button class="blue" onclick="setTemp(26)">26°C</button><br><br>

  <h2>Modos</h2>
  <button onclick="setModo('frio')">❄️ Frio</button>
  <button onclick="setModo('quente')">🔥 Quente</button>
  <button onclick="setModo('auto')">♻️ Auto</button>
  <button onclick="setModo('desumid')">💧 Desumid</button>

  <script>
    function ligar() { fetch('/ligar'); }
    function desligar() { fetch('/desligar'); }
    function setTemp(t) { fetch('/temp?t=' + t); }
    function setModo(m) { fetch('/modo?m=' + m); }
  </script>
</body>
</html>
)=====";
  server.send(200, "text/html", html);
}

// ================= CONTROLES =================
void handleLigar() {
  modo = 1;
  ac.on();
  ac.send();
  digitalWrite(blueLed, HIGH);
  server.send(200, "text/plain", "OK");
}

void handleDesligar() {
  modo = 0;
  ac.off();
  ac.send();
  digitalWrite(blueLed, LOW);
  server.send(200, "text/plain", "OK");
}

void handleTemp() {
  if (server.hasArg("t")) {
    int temp = server.arg("t").toInt();
    if (temp >= 16 && temp <= 30) {
      ac.setTemp(temp);
      ac.send();
      server.send(200, "text/plain", "Temperatura alterada");
      return;
    }
  }
  server.send(200, "text/plain", "Erro");
}

void handleModo() {
  if (server.hasArg("m")) {
    String m = server.arg("m");
    if (m == "frio")      ac.setMode(kGreeCool);
    else if (m == "quente") ac.setMode(kGreeHeat);
    else if (m == "auto")   ac.setMode(kGreeAuto);
    else if (m == "desumid") ac.setMode(kGreeDry);
    
    ac.send();
    server.send(200, "text/plain", "Modo alterado");
  }
}