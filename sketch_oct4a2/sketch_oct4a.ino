#ifdef ESP32
  #include <WiFi.h>
#else
  #include <ESP8266WiFi.h>
#endif

const char* ssid = "GOIDA_WIFI";
const char* password = "87654321";

WiFiServer server(80);

void setup() {
  Serial.begin(115200);  // Лучше 115200 для ESP32
  delay(1000);
  Serial.println("\n=== Запуск ESP32 Wi-Fi AP ===");

  // Устанавливаем режим точки доступа
  WiFi.mode(WIFI_AP_STA); // AP + STA на всякий случай

  // Создаём точку доступа на канале 1
  bool apResult = WiFi.softAP(ssid, password, 1);
  if (apResult) {
    Serial.println("Точка доступа создана успешно!");
  } else {
    Serial.println("Ошибка создания точки доступа!");
  }

  // Ждём немного, чтобы Wi-Fi успел стартовать
  delay(1000);

  IPAddress IP = WiFi.softAPIP();
  Serial.print("IP точки доступа: ");
  Serial.println(IP);

  server.begin();
  Serial.println("Сервер запущен на порту 80.");
}

void loop() {
  WiFiClient client = server.available();

  if (client) {
    Serial.println("Клиент подключился.");
    while (client.connected()) {

      // Читаем данные с Arduino
      if (Serial.available()) {
        String data = Serial.readStringUntil('\n');
        client.println(data); // Отправляем клиенту по Wi-Fi
      }

      // Если клиент что-то прислал — выводим
      if (client.available()) {
        String msg = client.readStringUntil('\n');
        Serial.print("От клиента: ");
        Serial.println(msg);
      }

      delay(5);
    }
    client.stop();
    Serial.println("Клиент отключился.");
  }
}