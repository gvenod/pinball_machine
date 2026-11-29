
//The RFID-RC522 connects to the Arduino Uno R4 WiFi via SPI and uses the standard MFRC522 library.
//Power with 3.3V (never 5V - as higher voltage will permanently damage the chip).

#include <SPI.h>
#include <MFRC522.h>

#define SS_PIN 10   // SDA / SS pin
#define RST_PIN 9   // Reset pin

MFRC522 rfid(SS_PIN, RST_PIN); // Create MFRC522 instance

void setup() {
  Serial.begin(9600);
  while (!Serial); // Wait for Serial Monitor to open on Uno R4
  
  SPI.begin();        // Initialize SPI bus
  rfid.PCD_Init();    // Initialize MFRC522 module
  delay(4);           // Optional delay for board stabilization
  
  // Verify wiring and firmware version
  rfid.PCD_DumpVersionToSerial();
  Serial.println("Scan an RFID card or key fob...");
}

void loop() {
  // Look for a new card
  if (!rfid.PICC_IsNewCardPresent()) {
    return;
  }

  // Select one of the cards and read its serial/UID
  if (!rfid.PICC_ReadCardSerial()) {
    return;
  }

  // Print the card's UID in HEX format
  Serial.print("Card UID:");
  String tagUID = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    Serial.print(rfid.uid.uidByte[i] < 0x10 ? " 0" : " ");
    Serial.print(rfid.uid.uidByte[i], HEX);
    
    // Store formatted UID string for easy comparison
    tagUID.concat(String(rfid.uid.uidByte[i] < 0x10 ? " 0" : " "));
    tagUID.concat(String(rfid.uid.uidByte[i], HEX));
  }
  Serial.println();
  tagUID.toUpperCase();

  // Example: Check for a specific authorized card
  // Replace "XX XX XX XX" with your card's actual UID from the Serial Monitor
  if (tagUID.substring(1) == "XX XX XX XX") {
    Serial.println("Access Granted!");
  } else {
    Serial.println("Unknown Tag.");
  }

  // Halt PICC and stop encryption on PCD so it doesn't repeatedly read the same card
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}