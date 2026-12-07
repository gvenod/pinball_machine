#include <WiFiS3.h>
#include <WiFiUdp.h>

const char* ssid = "PinballDisplay";
const char* pass = "pinball123";

IPAddress serverIP(192, 168, 4, 1); // Default SoftAP IP of CrowPanel
const unsigned int serverPort = 4210;

WiFiUDP udp;

void sendStatsToDisplay(String payload) {
  if (WiFi.status() != WL_CONNECTED) return;

  udp.beginPacket(serverIP, serverPort);
  udp.print(payload);
  // Serial.println("sending payload...");
  // Serial.println(payload);
  udp.endPacket();
}

void wifi_udp_setup() {
  // Connect to CrowPanel's Wi-Fi network
  // while (WiFi.begin(ssid, pass) != WL_CONNECTED) {
  //   delay(500);
  // }

  while (WiFi.begin(ssid) != WL_CONNECTED) {  // Connect without password
    delay(500);
  }

  udp.begin(4211); // Local UDP port
  Serial.println("Wifi UDP Ready...");

  //sendStatsToDisplay(score, ball, "Display initialized");
  sendStatsToDisplay(getDisplayFormat(GameState::STATE_ATTRACT));
}

void wifi_update_display(GameState currentState) {
  // Simulate scoring points every 2 seconds without blocking
  static unsigned long lastDemo = 0;
  if (millis() - lastDemo >= 2000) {
    lastDemo = millis();
    sendStatsToDisplay(getDisplayFormat(currentState));
  }
}