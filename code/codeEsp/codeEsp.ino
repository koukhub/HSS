#include <string>
#include <Arduino.h>
#include <WiFi.h>
#include <Adafruit_NeoPixel.h>
#include <ESPmDNS.h>
#include <DFRobotDFPlayerMini.h>
#include <WiFiUdp.h>

#define LED_PIN 4 
#define LED_COUNT 16

const char *ssid = "DAVE";
const char *password = "Password";

bool flashingLedState = false;

bool calling = false;

const int BUTTON_PIN = 10;
int lastButtonState = HIGH;
int buttonState = 0;
unsigned long lastMillis = 0;

const int TX_PIN = 6;
const int RX_PIN = 7;
bool playingState = false;

String floorName = "2nd floor";

Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);
const uint32_t colorRed = strip.Color(255, 0, 0);
const uint32_t colorOff = strip.Color(0, 0, 0);

HardwareSerial link(1);
DFRobotDFPlayerMini player;

WiFiUDP udp;
const unsigned int udpPort = 4210;


void broadcastCommand(String command);
void checkUDP();
void flash(int wait);


void setup() {
  Serial.begin(115200);
  // led  ring
  strip.begin();             
  strip.setBrightness(50);
  strip.clear();
  strip.show(); 
  // button
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  // DFPlayer
  link.begin(9600, SERIAL_8N1, RX_PIN, TX_PIN);
  delay(1500);

  if (player.begin(link, false, false)) {
    Serial.println("DFPlayer initialized!");
    player.volume(25);
  } else {
    Serial.println("DFPlayer initialization failed!");
}


  // wifi
  delay(10);

  // We start by connecting to a WiFi network

  Serial.println();
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.println("WiFi connected.");
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());
  udp.begin(udpPort);
  broadcastCommand("FLOORNAME:" + floorName);
}



void loop() {
  // anaunce floor name
  static unsigned long lastAnnouncement = 0;

  if (millis() - lastAnnouncement >= 5000) {
    lastAnnouncement = millis();

    broadcastCommand("FLOORNAME:" + floorName);
  }
  // update led
  if (calling) {
    flash(250);
    flashingLedState = true;
    if (!playingState) {
      player.play(1);
      playingState = true;
    }
  } else {
    if (flashingLedState) {
      strip.fill(colorOff);
      strip.show();
      flashingLedState = false;
    }
    if (playingState) {
      player.stop();
      playingState = false;
    }
  }
  checkUDP();
  // check button
  if (millis()-lastMillis > 50) {
    buttonState = digitalRead(BUTTON_PIN);

    if (buttonState != lastButtonState) {
      if (buttonState == LOW && calling) {
        Serial.println("Button pressed");
        calling = false;
        broadcastCommand("CONFIRMED:" + floorName);
      }
    }
    lastButtonState = buttonState;
    lastMillis = millis();
  }
}
void broadcastCommand(String command) {
    IPAddress broadcastIP = WiFi.localIP() | ~WiFi.subnetMask();

    udp.beginPacket(broadcastIP, udpPort);
    udp.print(command);
    udp.endPacket();
}
void checkUDP() {
    int packetSize = udp.parsePacket();

    if (packetSize > 0) {
        char buffer[100];

        int len = udp.read(buffer, sizeof(buffer) - 1);
        buffer[len] = '\0';

        String command = String(buffer);

        if (command == "CALL:" + floorName) {
            calling = true;
        }

        if (command == "STOP:" + floorName) {
            calling = false;
        }
    }
}
void flash(int wait) {

 
  static unsigned long previousMillis = 0;
  static bool ledState = false;
  const unsigned long interval = wait; 
  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;
    ledState = !ledState;
  
  if (ledState) {
    strip.fill(colorRed);
  } else {
    strip.fill(colorOff);
  }
  strip.show();
  }
}
