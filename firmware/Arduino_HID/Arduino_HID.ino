#include <SoftwareSerial.h>

const uint8_t PIN_SERIAL_RX = 10;
const uint8_t PIN_SERIAL_TX = 11;
const uint8_t PIN_TYPE_PASSWORD = 8;
const uint8_t PIN_SEND_SPACE = 9;

const uint8_t HID_REPORT_SIZE = 8;
const uint8_t HID_MOD_LEFT_SHIFT = 0x02;
const uint8_t HID_KEY_NONE = 0;
const uint8_t HID_KEY_ENTER = 40;
const uint8_t HID_KEY_SPACE = 44;

const uint8_t PASSWORD_LENGTH = 13;
const unsigned long DEBOUNCE_MS = 50;
const unsigned long KEY_RELEASE_MS = 100;
const unsigned long LOOP_PAUSE_MS = 200;
const unsigned long SPACE_PAUSE_MS = 1000;

SoftwareSerial espSerial(PIN_SERIAL_RX, PIN_SERIAL_TX);

uint8_t hidReport[HID_REPORT_SIZE] = {0};
String password;

bool spaceState = LOW;
bool spaceLastRead = LOW;
unsigned long spaceLastChange = 0;

bool typeState = LOW;

void setup() {
  Serial.begin(9600);
  espSerial.begin(9600);
  pinMode(PIN_TYPE_PASSWORD, INPUT);
  pinMode(PIN_SEND_SPACE, INPUT);
}

void loop() {
  while (espSerial.available() != 0) {
    char c = espSerial.read();
    password += c;
  }

  checkTriggers();
}

void checkTriggers() {
  bool typeRead = digitalRead(PIN_TYPE_PASSWORD);
  bool spaceRead = digitalRead(PIN_SEND_SPACE);

  if (spaceRead != spaceLastRead) {
    spaceLastChange = millis();
  }
  if ((millis() - spaceLastChange) > DEBOUNCE_MS) {
    if (spaceRead != spaceState) {
      spaceState = spaceRead;
      if (spaceState == HIGH) {
        pressKey(HID_KEY_SPACE);
        delay(SPACE_PAUSE_MS);
      }
    }
  }

  delay(LOOP_PAUSE_MS);

  if (typeRead != typeState) {
    typeState = typeRead;
    if (typeState == HIGH) {
      typePassword();
      pressKey(HID_KEY_ENTER);
      password = "";
    }
  }

  spaceLastRead = spaceRead;
}

void typePassword() {
  for (uint8_t i = 0; i < PASSWORD_LENGTH; i++) {
    char c = password[i];
    uint8_t keyCode = keyCodeFor(c);

    if (keyCode == HID_KEY_NONE) {
      continue;
    }
    if (isUpperCase(c)) {
      pressKeyWithShift(keyCode);
    } else {
      pressKey(keyCode);
    }
  }
}

uint8_t keyCodeFor(char c) {
  if (c >= 'a' && c <= 'z') {
    return 4 + (c - 'a');
  }
  if (c >= 'A' && c <= 'Z') {
    return 4 + (c - 'A');
  }
  if (c >= '1' && c <= '9') {
    return 30 + (c - '1');
  }

  switch (c) {
    case '0': return 39;
    case ' ': return HID_KEY_SPACE;
    case '!': return 207;
    case '@': return 206;
    case '#': return 204;
    case '%': return 196;
    case '^': return 195;
    case '&': return 199;
    case '*': return 85;
    case '(': return 182;
    case ')': return 183;
    default:  return HID_KEY_NONE;
  }
}

void pressKey(uint8_t keyCode) {
  hidReport[2] = keyCode;
  Serial.write(hidReport, HID_REPORT_SIZE);
  releaseKeys();
}

void pressKeyWithShift(uint8_t keyCode) {
  hidReport[0] = HID_MOD_LEFT_SHIFT;
  hidReport[2] = keyCode;
  Serial.write(hidReport, HID_REPORT_SIZE);
  releaseKeys();
}

void releaseKeys() {
  hidReport[0] = 0;
  hidReport[2] = 0;
  Serial.write(hidReport, HID_REPORT_SIZE);
  delay(KEY_RELEASE_MS);
}
