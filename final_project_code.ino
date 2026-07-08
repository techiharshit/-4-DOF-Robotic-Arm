#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "BluetoothSerial.h"
#include <WiFi.h>
#include <HTTPClient.h>

/* ---------- OLED CONFIG ---------- */
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDR 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

/* ---------- MQ-2 PINS ---------- */
#define MQ2_SENSOR_1 34
#define MQ2_SENSOR_2 35

/* ---------- BLUETOOTH ---------- */
BluetoothSerial serialBT;
char btSignal;

/* ---------- MOTOR CONFIG ---------- */
int Speed = 120;
#define R 0
#define L 1

int enA = 5;
int enB = 23;
int IN1 = 14;
int IN2 = 27;
int IN3 = 19;
int IN4 = 18;

/* ---------- THINGSPEAK CONFIG ---------- */
const char* ssid = "Harshit1729";
const char* password = "Harshit@1729";
String apiKey = "XIW4NOQF45D2LBD0";
String server = "http://api.thingspeak.com/update";

unsigned long lastUpload = 0;
const long uploadInterval = 20000;

/* ---------- WIFI CONNECT (NON-BLOCKING) ---------- */
void connectWiFi() {
  Serial.print("Connecting WiFi");
  WiFi.begin(ssid, password);

  unsigned long startTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startTime < 10000) {
    Serial.print(".");
    delay(500);
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi Connected");
  } else {
    Serial.println("\nWiFi Failed – running offline");
  }
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("SETUP STARTED");

  serialBT.begin("Harshit ESP Emergency");

  analogReadResolution(12);
  Wire.begin(21, 22);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED FAILED");
    while (1);
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Emergency System");
  display.display();
  delay(1500);

  pinMode(enA, OUTPUT);
  pinMode(enB, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  ledcSetup(R, 5000, 8);
  ledcAttachPin(enA, R);
  ledcSetup(L, 5000, 8);
  ledcAttachPin(enB, L);

  stopMotor();

  connectWiFi();
}

void loop() {
  Serial.println("LOOP RUNNING");

  /* ---------- MQ-2 MOVING AVERAGE ---------- */
  int gas1 = (analogRead(MQ2_SENSOR_1) +
              analogRead(MQ2_SENSOR_1) +
              analogRead(MQ2_SENSOR_1)) / 3;

  int gas2 = (analogRead(MQ2_SENSOR_2) +
              analogRead(MQ2_SENSOR_2) +
              analogRead(MQ2_SENSOR_2)) / 3;

  /* ---------- SERIAL PLOTTER ---------- */
  Serial.print(gas1);
  Serial.print(",");
  Serial.println(gas2);

  /* ---------- OLED DISPLAY ---------- */
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("MQ-2 GAS MONITOR");

  display.setCursor(0, 20);
  display.print("Sensor 1: ");
  display.println(gas1);

  display.setCursor(0, 35);
  display.print("Sensor 2: ");
  display.println(gas2);

  display.setCursor(0, 50);
  if (gas1 > 2000 || gas2 > 2000)
    display.println("!!! GAS ALERT !!!");
  else
    display.println("Status: Normal");

  display.display();

  /* ---------- THINGSPEAK UPLOAD ---------- */
  if (WiFi.status() == WL_CONNECTED && millis() - lastUpload > uploadInterval) {
    HTTPClient http;
    String url = server + "?api_key=" + apiKey +
                 "&field1=" + String(gas1) +
                 "&field2=" + String(gas2);
    http.begin(url);
    http.GET();
    http.end();
    lastUpload = millis();
    Serial.println("ThingSpeak Updated");
  }

  /* ---------- BLUETOOTH CONTROL ---------- */
  if (serialBT.available()) {
    btSignal = serialBT.read();

    if (btSignal >= '0' && btSignal <= '9')
      Speed = map(btSignal - '0', 0, 9, 100, 255);
    if (btSignal == 'q') Speed = 255;

    if (btSignal == 'F') forward();
    else if (btSignal == 'B') backward();
    else if (btSignal == 'L') left();
    else if (btSignal == 'R') right();
    else if (btSignal == 'S') stopMotor();
  }

  delay(500);
}

/* ---------- MOTOR FUNCTIONS ---------- */
void forward() {
  ledcWrite(R, Speed);
  ledcWrite(L, Speed);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void backward() {
  ledcWrite(R, Speed);
  ledcWrite(L, Speed);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void left() {
  ledcWrite(R, Speed);
  ledcWrite(L, Speed);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void right() {
  ledcWrite(R, Speed);
  ledcWrite(L, Speed);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void stopMotor() {
  ledcWrite(R, 0);
  ledcWrite(L, 0);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}
