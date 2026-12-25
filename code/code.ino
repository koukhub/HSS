#include <string>
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Adafruit_NeoPixel.h>
#include <ESPmDNS.h>

#define LED_PIN 4 
#define LED_COUNT 16

const char *ssid = "DAVE";
const char *password = "Luci1976";
const char* mdnsName = "HSS";
bool flashingOn = false;
bool flashingLedState = false;

WebServer server(80);
Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);
const uint32_t colorRed = strip.Color(255, 0, 0);
const uint32_t colorOff = strip.Color(0, 0, 0);

void handleRoot() {
  String page = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>HSS Control</title>
</head>
<body>
  <h1>HSS LED Control</h1>

  <button onclick="fetch('/on')">Start Flashing</button>
  <button onclick="fetch('/off')">Stop Flashing</button>
</body>
</html>
)rawliteral";
  server.send(200, "text/html", page);
}

void setup() {
  // led  ring
  strip.begin();           
  strip.show();            
  strip.setBrightness(50);
  // wifi
  Serial.begin(115200);
  pinMode(5, OUTPUT);  // set the LED pin mode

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

  if (!MDNS.begin(mdnsName)) {
    Serial.println("mDNS failed");
  } else {
    Serial.println("mDNS started: http://");
    Serial.println(mdnsName);
    Serial.println(".local/");
  }

  server.on("/", handleRoot);
  server.on("/on", HTTP_GET, []() {
    flashingOn = true;
    server.send(200, "text/plain", "ON");
  });

  server.on("/off", HTTP_GET, []() {
    flashingOn = false;
    server.send(200, "text/plain", "OFF");
  });

  server.begin();
}


void loop() {
  // update led
  if (flashingOn) {
    flash(250);
    flashingLedState = true;
  } else if (flashingLedState) {
      strip.fill(colorOff);
      strip.show();
      flashingLedState = false;
    }
  server.handleClient();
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
