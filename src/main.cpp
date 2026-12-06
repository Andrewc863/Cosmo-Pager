#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Keypad.h>
#include "driver/ledc.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

const char* mqtt_server = "broker.hivemq.com";

WiFiClient espClient;
PubSubClient client(espClient);

#define LED_PIN 5
#define BUZZER_PIN 4

String lastReceived = "";
String currentMessage = "";

unsigned long lastKeyPressTime = 0;
int lastKey = -1;
int tapCount = 0;

bool screenDirty = true;

// buzzer state machine
unsigned long buzzerStart = 0;
int buzzerStep = 0;

// throttling timers
unsigned long nextMQTT = 0;
unsigned long nextKeyScan = 0;

// Keypad
const byte ROWS = 4;
const byte COLS = 4;

char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};

byte rowPins[ROWS] = {13, 12, 14, 27};
byte colPins[COLS] = {26, 25, 33, 32};

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// T9 dictionary
String t9Map[10] = {
  " ",        // 0 = space
  ".,!?-",    // 1 = punctuation
  "ABC",
  "DEF",
  "GHI",
  "JKL",
  "MNO",
  "PQRS",
  "TUV",
  "WXYZ"
};

void drawScreen() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.println("Cosmo Pager");

  display.setCursor(0, 20);
  display.println("Msg:");
  display.setCursor(0, 30);
  display.println(currentMessage);

  display.setCursor(0, 50);
  display.println("Recv:");
  display.setCursor(0, 60);
  display.println(lastReceived);

  display.display();
}

void callback(char* topic, byte* payload, unsigned int length) {
  lastReceived = "";
  for (unsigned int i = 0; i < length; i++) {
    lastReceived += (char)payload[i];
  }

  digitalWrite(LED_PIN, HIGH);

  // start buzzer sequence
  buzzerStep = 1;
  buzzerStart = millis();

  screenDirty = true;
}

void setup() {
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  // LEDC timer
  ledc_timer_config_t timerConfig;
  timerConfig.speed_mode      = LEDC_LOW_SPEED_MODE;
  timerConfig.timer_num       = LEDC_TIMER_0;
  timerConfig.duty_resolution = LEDC_TIMER_8_BIT;
  timerConfig.freq_hz         = 2000;
  timerConfig.clk_cfg         = LEDC_AUTO_CLK;
  ledc_timer_config(&timerConfig);

  // LEDC channel
  ledc_channel_config_t channelConfig;
  channelConfig.gpio_num   = BUZZER_PIN;
  channelConfig.speed_mode = LEDC_LOW_SPEED_MODE;
  channelConfig.channel    = LEDC_CHANNEL_0;
  channelConfig.timer_sel  = LEDC_TIMER_0;
  channelConfig.duty       = 0;
  channelConfig.hpoint     = 0;
  ledc_channel_config(&channelConfig);

  // Wokwi WiFi
  WiFi.mode(WIFI_STA);
  WiFi.begin("Wokwi-GUEST", "", 6);

  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);

  Wire.begin(21, 22);

  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  drawScreen();
}

void loop() {

  // non-blocking WiFi wait
  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  // throttled MQTT loop
  if (millis() > nextMQTT) {
    if (!client.connected()) {
      client.connect("CosmoPagerWokwi");
      client.subscribe("cosmo/pager");
    }
    client.loop();
    nextMQTT = millis() + 50; // 20 Hz
  }

  // buzzer state machine
  if (buzzerStep == 1 && millis() - buzzerStart > 10) {
    ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, 880);
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 128);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
    buzzerStep = 2;
    buzzerStart = millis();
  }

  if (buzzerStep == 2 && millis() - buzzerStart > 30) {
    ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, 1175);
    buzzerStep = 3;
    buzzerStart = millis();
  }

  if (buzzerStep == 3 && millis() - buzzerStart > 30) {
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
    buzzerStep = 0;
    digitalWrite(LED_PIN, LOW);
    screenDirty = true;
  }

  // throttled keypad scanning
  char key = 0;
  if (millis() > nextKeyScan) {
    key = keypad.getKey();
    nextKeyScan = millis() + 30; // 33 Hz
  }

  if (key) {

    if (key >= '0' && key <= '9') {
      int num = key - '0';

      char letter = t9Map[num][tapCount % t9Map[num].length()];

      if (millis() - lastKeyPressTime < 1200 && lastKey == num) {
        // Replace last character
        if (currentMessage.length() > 0) {
          currentMessage[currentMessage.length() - 1] = letter;
        }
        tapCount++;
      } else {
        // Start new letter
        currentMessage += letter;
        tapCount = 1;
      }

      lastKey = num;
      lastKeyPressTime = millis();
      screenDirty = true;
    }

    if (key == '#') {
      client.publish("cosmo/pager", currentMessage.c_str());
      currentMessage = "";
      screenDirty = true;
    }

    if (key == '*') {
      if (currentMessage.length() > 0) {
        currentMessage.remove(currentMessage.length() - 1);
        screenDirty = true;
      }
    }
  }

  // redraw only when needed
  if (screenDirty) {
    drawScreen();
    screenDirty = false;
  }
}
