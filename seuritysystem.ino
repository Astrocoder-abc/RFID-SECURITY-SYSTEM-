#include <SPI.h>
#include <MFRC522.h>
#include <LiquidCrystal.h>
#include <Servo.h>

#if defined(__AVR__)
  #include <avr/wdt.h>
#else
  // No hardware watchdog on non-AVR boards (ESP32, Due, Uno R4...)
  static inline void wdt_disable() {}
  static inline void wdt_reset() {}
  static inline void wdt_enable(int) {}
  #define WDTO_8S 0
#endif

#define SS_PIN 10
#define RST_PIN 9
#define SERVO_PIN 8

MFRC522 rfid(SS_PIN, RST_PIN);
LiquidCrystal lcd(7, 6, 5, 4, 3, 2);
Servo doorServo;

// ---- Servo angles ----
const int SERVO_CLOSED = 0;    // 0 deg (east) - locked position
const int SERVO_OPEN   = 90;   // 90 deg (north) - unlocked position
const unsigned long SERVO_SETTLE_MS = 500;  // time to physically reach a position

// ---- Timing ----
const unsigned long DOOR_OPEN_MS     = 5000;
const unsigned long MSG_VERIFIED_MS  = 1500;
const unsigned long MSG_SECURED_MS   = 1500;
const unsigned long MSG_DENIED_MS    = 2000;
const unsigned long INIT_MS          = 2000;
const unsigned long SCAN_COOLDOWN_MS = 3000;  // ignore re-scans within this window

// Replace with your card UID
byte allowedUID[] = {0xC1, 0x8C, 0x5E, 0x24};

unsigned long lastScanTime = 0;

bool matchUID(byte *uid, byte size) {
  if (size != 4) return false;
  for (byte i = 0; i < 4; i++) {
    if (uid[i] != allowedUID[i]) return false;
  }
  return true;
}

// Waits in small chunks, petting the watchdog each time, so a long
// wait is never mistaken for a hang and reset mid-sequence
void safeDelay(unsigned long ms) {
  unsigned long start = millis();
  while (millis() - start < ms) {
    wdt_reset();
    delay(50);
  }
}

void showMessage(const char* line1, const char* line2) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(line1);
  lcd.setCursor(0, 1);
  lcd.print(line2);
}

void showScanScreen() {
  showMessage("AUTH TERMINAL", "PRESENT TAG");
}

void setup() {
#if defined(__AVR__)
  MCUSR = 0;      // clear any stale watchdog-reset flag
#endif
  wdt_disable();  // starts OFF so a failed self-test below can't loop-reboot

  Serial.begin(9600);

  SPI.begin();
  rfid.PCD_Init();

  lcd.begin(16, 2);

  // Confirm the RFID reader is actually responding over SPI before
  // trusting it for access control
  byte version = rfid.PCD_ReadRegister(MFRC522::VersionReg);
  if (version == 0x00 || version == 0xFF) {
    showMessage("RFID HW ERROR", "CHECK WIRING");
    Serial.println("RFID not responding - check wiring/power");
    while (true) delay(100);  // halt safely; watchdog is still off here
  }

  // Servo stays attached and holding at the locked position at all
  // times. Deliberately NOT detaching when locked: an unpowered servo
  // has no holding torque and could be forced open by hand.
  doorServo.attach(SERVO_PIN);
  doorServo.write(SERVO_CLOSED);   // boot to closed/locked position (0 deg)
  delay(SERVO_SETTLE_MS);

  showMessage("SECURE ACCESS", "INITIALIZING");
  delay(INIT_MS);

  showScanScreen();

  wdt_enable(WDTO_8S);  // init succeeded - arm the watchdog
}

void loop() {
  wdt_reset();

  if (!rfid.PICC_IsNewCardPresent())
    return;

  if (!rfid.PICC_ReadCardSerial())
    return;

  // Ignore re-scans that happen too soon after the last one, so a
  // card lingering near the reader can't immediately re-trigger
  if (millis() - lastScanTime < SCAN_COOLDOWN_MS) {
    rfid.PICC_HaltA();
    rfid.PCD_StopCrypto1();
    return;
  }
  lastScanTime = millis();

  Serial.print("UID: ");
  for (byte i = 0; i < rfid.uid.size; i++) {
    Serial.print(rfid.uid.uidByte[i], HEX);
    Serial.print(" ");
  }
  Serial.println();

  if (matchUID(rfid.uid.uidByte, rfid.uid.size)) {
    Serial.println("Access granted");

    showMessage("IDENTITY", "VERIFIED");
    safeDelay(MSG_VERIFIED_MS);

    showMessage("BASE ACCESS", "GRANTED");

    doorServo.write(SERVO_OPEN);      // rotate to 90 deg (north) - unlock
    safeDelay(DOOR_OPEN_MS);
    doorServo.write(SERVO_CLOSED);    // return to 0 deg (east) - locked
    delay(SERVO_SETTLE_MS);

    showMessage("PERIMETER", "SECURED");
    safeDelay(MSG_SECURED_MS);

  } else {
    Serial.println("Access denied");

    showMessage("ACCESS DENIED", "INVALID UID");
    safeDelay(MSG_DENIED_MS);
  }

  showScanScreen();

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}