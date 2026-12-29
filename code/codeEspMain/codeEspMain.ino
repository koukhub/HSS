#include <string>
#include <Arduino.h>
#include <WiFi.h>
#include <Adafruit_NeoPixel.h>
#include <ESPmDNS.h>
#include <DFRobotDFPlayerMini.h>
#include <WebServer.h>
#include <WiFiUdp.h>

#define LED_PIN 4
#define LED_COUNT 16

const char *ssid = "DAVE";
const char *password = "Password";
const char* mdnsName = "HSS";

bool flashingLedState = false;

bool calling = false;
bool stopCalling = false;
String stoppedFloor = "";

const int BUTTON_PIN = 10;
int lastButtonState = HIGH;
int buttonState = 0;
unsigned long lastMillis = 0;

const int TX_PIN = 6;
const int RX_PIN = 7;
bool playingState = false;

String floorName = "1st floor";
String floors = floorName;

WebServer server(80);

WiFiUDP udp;
const unsigned int udpPort = 4210;

Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);
const uint32_t colorRed = strip.Color(255, 0, 0);
const uint32_t colorOff = strip.Color(0, 0, 0);

HardwareSerial link(1);
DFRobotDFPlayerMini player;

void broadcastCommand(String command);
void checkUDP();
void flash(int wait);

void handleCall() {
    String requestedFloor = server.arg("floor");
    broadcastCommand("CALL:" + requestedFloor);
    if (requestedFloor == floorName) {
        calling = true;
    }

    server.send(204);
}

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
  <hr>
  <div id="buttons"></div>
  <script>
        const floors = {};
        function toggle(button, floor, note) {
          const isCalling = button.dataset.calling === "true";

          if (!isCalling) {
              updateButton(button, floor, note, true);
              fetch("/call?floor=" + encodeURIComponent(floor));
          } else {
              updateButton(button, floor, note, false);
              fetch("/stop?floor=" + encodeURIComponent(floor));
          }
        }
        setInterval(async () => {
            const response = await fetch("/stopcall");

            if (response.status === 200) {
                const callName = await response.text();
                const floor = floors[callName];

                if (floor && floor.button.dataset.calling === "true") {
                  updateButton(floor.button, callName, floor.note, false);
                }
            }
            
        }, 500);
        function addButton(floor) {
          const container = document.getElementById("buttons");

          if (document.getElementById("button-" + floor)) {
              return;
          }

          const button = document.createElement("button");

          button.id = "button-" + floor;
          button.textContent = "Call " + floor;
          button.style.backgroundColor = "#48c95b";
          button.style.color = "white";
          button.style.borderRadius = "25px";
          button.style.padding = "10px 20px";

          button.onclick = function() {
              toggle(button, floor, note);
          };

          container.appendChild(button);
          const note = document.createElement("span");

          note.textContent = "...";
          note.style.marginLeft = "12px";
          container.appendChild(note);
          floors[floor] = {
            button: button,
            note: note
          };
        }
        async function updateFloors() {
          const response = await fetch("/floors");
          const text = await response.text();

          text.split(",").forEach(floor => {
              addButton(floor.trim());
          });
        }

      setInterval(updateFloors, 1000);

      updateFloors();
    function updateButton(button, floor, note, isCalling) {
      button.dataset.calling = String(isCalling);

      if (isCalling) {
          button.textContent = "Stop calling " + floor;
          button.style.backgroundColor = "#ff0000";
          note.textContent = "Calling " + floor + "...";
      } else {
          button.textContent = "Call " + floor;
          button.style.backgroundColor = "#48c95b";
          note.textContent = "Stopped calling " + floor;
      }
    }
  </script>
</body>
</html>
)rawliteral";
  server.send(200, "text/html", page);
}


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
  udp.begin(udpPort);
  if (!MDNS.begin(mdnsName)) {
    Serial.println("mDNS failed");
  } else {
    Serial.println("mDNS started: http://");
    Serial.println(mdnsName);
    Serial.println(".local/");
  }

  server.on("/", handleRoot);
  server.on("/call", handleCall);
  server.on("/stopcall", HTTP_GET, []() {
      if (stoppedFloor != "") {
          String floor = stoppedFloor;
          stoppedFloor = "";

          server.send(200, "text/plain", floor);
      } else {
          server.send(204);
      }
  });
  server.on("/stop", HTTP_GET, []() {
      String requestedFloor = server.arg("floor");

      broadcastCommand("STOP:" + requestedFloor);

      if (requestedFloor == floorName) {
          calling = false;
      }

      server.send(204);
  });
  server.on("/floors", HTTP_GET, []() {
    server.send(200, "text/plain", floors);
  });

  server.begin();
}



void loop() {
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
  server.handleClient();
  checkUDP();

  // check button
  if (millis()-lastMillis > 50) {
    buttonState = digitalRead(BUTTON_PIN);

    if (buttonState != lastButtonState) {
      if (buttonState == LOW && calling) {
        Serial.println("Button pressed");
        calling = false;
        stoppedFloor = floorName;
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
        if (command.startsWith("CONFIRMED:")) {
          String confirmedFloor = command.substring(10);

          stoppedFloor = confirmedFloor;
        }
        if (command.startsWith("FLOORNAME:")) {
          String newFloor = command.substring(10);

          if (newFloor.length() > 0) {
              String list = "," + floors + ",";

              if (list.indexOf("," + newFloor + ",") == -1) {
                  floors += "," + newFloor;
                  Serial.println("Discovered: " + newFloor);
              }
          }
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
