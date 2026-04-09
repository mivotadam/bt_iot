#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>


#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

const char* ssid = "Wokwi-GUEST"; 
const char* password = "";

// Telegram
#define BOTtoken "8756490767:AAHZK-M6RkJTDDBQILXwf56RLo90jP0VOwE"
#define CHAT_ID "6188946299"

#define DHTPIN 4
#define DHTTYPE DHT22
#define PIR_PIN 13
#define LED_PIN 12
#define BUZZER_PIN 14

DHT dht(DHTPIN, DHTTYPE);
WiFiClientSecure client;
UniversalTelegramBot bot(BOTtoken, client);

int botRequestDelay = 1000;
unsigned long lastTimeBotRan;

void handleNewMessages(int numNewMessages) {
  for (int i = 0; i < numNewMessages; i++) {
    String chat_id = String(bot.messages[i].chat_id);
    if (chat_id != CHAT_ID) {
      bot.sendMessage(chat_id, "Bạn không có quyền điều khiển!", "");
      continue;
    }

    String text = bot.messages[i].text;
    if (text == "/start") {
      String welcome = "Chào mừng bạn đến với Trang trại thông minh.\n";
      welcome += "/status : Xem nhiệt độ, độ ẩm\n";
      welcome += "/led_on : Bật đèn\n";
      welcome += "/led_off : Tắt đèn\n";
      bot.sendMessage(chat_id, welcome, "");
    }
    if (text == "/led_on") { digitalWrite(LED_PIN, HIGH); bot.sendMessage(chat_id, "Đèn đã BẬT", ""); }
    if (text == "/led_off") { digitalWrite(LED_PIN, LOW); bot.sendMessage(chat_id, "Đèn đã TẮT", ""); }
    if (text == "/status") {
      float t = dht.readTemperature();
      float h = dht.readHumidity();
      bot.sendMessage(chat_id, "Nhiệt độ: " + String(t) + "°C\nĐộ ẩm: " + String(h) + "%", "");
    }
  }
}

void updateOLED(float t, float h, int motion) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("GIAM SAT TRANG TRAI");
  display.drawLine(0, 10, 128, 10, WHITE);
  
  display.setCursor(0, 20);
  display.printf("Nhiet do: %.1f C", t);
  display.setCursor(0, 35);
  display.printf("Do am   : %.1f %%", h);
  
  display.setCursor(0, 55);
  if (motion == HIGH) display.print(" canh bao: CO cd");
  else display.print(" An ninh: On dinh");
  
  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIR_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  
  dht.begin();

  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("OLED failed"));
  }
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setCursor(0, 20);
  display.print("Dang ket noi WiFi...");
  display.display();

  WiFi.begin(ssid, password);
  client.setInsecure();

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  display.clearDisplay();
  display.setCursor(0, 20);
  display.print("WiFi Connected!");
  display.display();
  delay(1000);
}

void loop() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  int motion = digitalRead(PIR_PIN);

  
  updateOLED(t, h, motion);

  if (millis() > lastTimeBotRan + botRequestDelay) {
    int numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    while (numNewMessages) {
      handleNewMessages(numNewMessages);
      numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    }
    lastTimeBotRan = millis();
  }

  if (motion == HIGH) {
    digitalWrite(LED_PIN, HIGH);
    tone(BUZZER_PIN, 1000);
    bot.sendMessage(CHAT_ID, "CANH BAO: Phat hien chuyen dong!", "");
    delay(2000); 
  } else {
    noTone(BUZZER_PIN);
  }
}