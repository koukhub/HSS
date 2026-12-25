#include <string>
#include <Arduino.h>
#include <WiFi.h>
#include <Adafruit_NeoPixel.h>
#include <ESPmDNS.h>

#define LED_PIN 4 
#define LED_COUNT 16

const char *ssid = "DAVE";
const char *password = "Luci1976";
const char* mdnsName = "HSS"
bool flashingOn = false;
bool flashingLedState = false;

NetworkServer server(80);
Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);
const uint32_t colorRed = strip.Color(255, 0, 0);
const uint32_t colorOff = strip.Color(0, 0, 0);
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
  NetworkClient client = server.accept();  // listen for incoming clients

  if (client) {                     // if you get a client,
    Serial.println("New Client.");  // print a message out the serial port
    String currentLine = "";        // make a String to hold incoming data from the client
    while (client.connected()) {    // loop while the client's connected
      if (client.available()) {     // if there's bytes to read from the client,
        char c = client.read();     // read a byte, then
        Serial.write(c);            // print it out the serial monitor
        if (c == '\n') {            // if the byte is a newline character

          // if the current line is blank, you got two newline characters in a row.
          // that's the end of the client HTTP request, so send a response:
          if (currentLine.length() == 0) {
            // HTTP headers always start with a response code (e.g. HTTP/1.1 200 OK)
            // and a content-type so the client knows what's coming, then a blank line:
            client.println("HTTP/1.1 200 OK");
            client.println("Content-type:text/html");
            client.println();

            // the content of the HTTP response follows the header:
            client.print("Click <a href=\"/H\">here</a> to turn the LED on pin 5 on.<br>");
            client.print("Click <a href=\"/L\">here</a> to turn the LED on pin 5 off.<br>");

            // The HTTP response ends with another blank line:
            client.println();
            // break out of the while loop:
            break;
          } else {  // if you got a newline, then clear currentLine:
            currentLine = "";
          }
        } else if (c != '\r') {  // if you got anything else but a carriage return character,
          currentLine += c;      // add it to the end of the currentLine
        }

        // Check to see if the client request was "GET /H" or "GET /L":
        if (currentLine.endsWith("GET /H")) {
          flashingOn = true; // GET /H turns the LED on
        }
        if (currentLine.endsWith("GET /L")) {
          flashingOn = false;
        }
      }
    }
    // close the connection:
    client.stop();
    Serial.println("Client Disconnected.");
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
