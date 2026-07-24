# RFID-SECURITY-SYSTEM-
Its a respository which allows for keycard based controlled opening and closing of gates.
Here's a requirements section you can drop straight into a GitHub README:

HARDWARE REQUIRED:
Arduino Uno (or compatible R3 board)

MFRC522 RFID reader module

RFID tag/card (13.56MHz, compatible with MFRC522)

16x2 character LCD display (HD44780-compatible)

SG90 micro servo motor

10kΩ potentiometer (for LCD contrast, V0 pin)

Breadboard and jumper wires

Separate 5V power supply for the servo (recommended — do not power servo off Arduino's 5V pin alongside the LCD/RFID)

USB cable (for programming/power to Arduino)

SOFTWARE/LIBRARIES REQUIRED:

Arduino IDE

SPI.h — built into Arduino IDE core (no install needed)

MFRC522.h — install via Library Manager (search "MFRC522" by GithubCommunity/miguelbalboa)

LiquidCrystal.h — built into Arduino IDE core (no install needed)

Servo.h — built into Arduino IDE core (no install needed)

WIRING/PIN CONFIGURATIONS:

MFRC522 (RFID reader) — SPI

SDA/SS → Pin 10

RST → Pin 9

MOSI → Pin 11

MISO → Pin 12

SCK → Pin 13

VCC → 3.3V (not 5V — this will damage the module)

GND → GND

LCD (16x2, 6-pin mode)

RS → Pin 7

EN → Pin 6

D4 → Pin 5

D5 → Pin 4

D6 → Pin 3

D7 → Pin 2

V0 → wiper of 10kΩ potentiometer (other two legs to 5V and GND)

R/W → GND

VSS → GND

VDD → 5V

Backlight A/K → 5V / GND (through resistor if required by your specific LCD)

SERVO:

Signal → Pin 8

VCC → separate 5V supply (recommended)

GND → common ground with Arduino

SETUP STEPS:
Install the MFRC522 library via Arduino IDE Library Manager

Wire components per the pinout above

Scan your RFID card once with a basic UID-read sketch (or check Serial Monitor output from this sketch) to get its UID

Replace the allowedUID[] array in the code with your card's actual UID bytes

Upload the sketch

Open Serial Monitor (9600 baud) to confirm boot messages and scanned UIDs

NOTES:

Servo angles: SERVO_CLOSED = 0°, SERVO_OPEN = 90° — adjust these constants to match your physical mounting orientation

SG90 is low-torque (~1.5–1.8 kg·cm) — adequate for light mechanisms only; a real door swing may need a stronger servo (e.g. MG996R) or reduced mechanical load

Watchdog timer auto-recovers the board if it ever hangs (AVR boards only)
