#include <WiFi.h> // Работает для ESP32 и ESP32-S2

// ====== Wi-Fi Access Point Configuration ======
const char* ssid = "GOIDAAACODEEEEEEE";   // Название сети
const char* password = "12345678";        // Пароль (минимум 8 символов)

// Web-сервер на порту 80
WiFiServer server(80);

// Используем второй UART (TX=17, RX=16)
HardwareSerial mySerial(1);

String lastData = "";  // Буфер для данных от Arduino
unsigned long lastRead = 0;

void setup() {
  Serial.begin(115200);
  mySerial.begin(9600, SERIAL_8N1, 16, 17); // RX=16, TX=17

  delay(1000);
  Serial.println("\n[INFO] Starting Wi-Fi Access Point...");

  // Запускаем точку доступа
  bool result = WiFi.softAP(ssid, password);
  if (result) {
    Serial.println("[OK] Access Point started!");
    Serial.print("SSID: ");
    Serial.println(ssid);
    Serial.print("IP address: ");
    Serial.println(WiFi.softAPIP());
  } else {
    Serial.println("[ERROR] Failed to start AP!");
  }

  // Запускаем веб-сервер
  server.begin();
  Serial.println("[INFO] Web server started.");
}

void loop() {
  // Чтение данных от Arduino
  while (mySerial.available()) {
    char c = mySerial.read();
    if (c == '\n') {
      lastData.trim();
      Serial.print("[DATA] From Arduino: ");
      Serial.println(lastData);
      lastRead = millis();
      continue;
    }
    lastData += c;
  }

  // Обработка веб-клиентов
  WiFiClient client = server.available();
  if (!client) return;

  Serial.println("[INFO] New client connected.");
  String request = client.readStringUntil('\r');
  client.flush();

  // ===== Если браузер запрашивает только данные (AJAX) =====
  if (request.indexOf("GET /data") >= 0) {
    client.println("HTTP/1.1 200 OK");
    client.println("Content-Type: text/plain");
    client.println("Connection: close");
    client.println();
    client.println(lastData);
    client.stop();
    Serial.println("[INFO] Sent AJAX data.");
    return;
  }

  // ===== Основная HTML-страница =====
  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/html; charset=utf-8");
  client.println("Connection: close");
  client.println();
  client.println("<!DOCTYPE html><html>");
  client.println("<head><meta charset='UTF-8'><title>ESP32-S2 Sensor Monitor</title>");
  client.println("<style>");
  client.println("body { font-family: sans-serif; background: #f2f2f2; padding: 20px; }");
  client.println("h1 { color: #333; }");
  client.println("#data { background: #fff; padding: 15px; border-radius: 10px; border: 1px solid #ccc; font-size: 1.1em; }");
  client.println("#status { font-size: 0.9em; color: #666; margin-top: 10px; }");
  client.println("</style>");
  client.println("</head>");
  client.println("<body>");
  client.println("<h1>Данные с Arduino UNO</h1>");
  client.println("<div id='data'>Загрузка данных...</div>");
  client.println("<div id='status'>Обновление каждые 2 секунды</div>");
  client.println("<script>");
  client.println("function updateData(){");
  client.println("fetch('/data').then(r=>r.text()).then(t=>{");
  client.println("document.getElementById('data').textContent = t || 'Нет данных';");
  client.println("});");
  client.println("}");
  client.println("setInterval(updateData, 2000);");
  client.println("updateData();");
  client.println("</script>");
  client.println("</body></html>");
  client.println();

  client.stop();
  Serial.println("[INFO] Client disconnected.");
}