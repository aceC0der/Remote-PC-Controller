#include <Arduino.h>
#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <EEPROM.h>

#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

#include "secrets.h"

const int PIN_UNO_RX = 16;
const int PIN_UNO_TX = 17;
const int PIN_TRIGGER_FIRST = 4;
const int PIN_TRIGGER_SECOND = 2;
const int PIN_WIFI_STATUS = 19;

const int EEPROM_SIZE = 256;
const int ADDR_RAW_INPUT = 0;
const int ADDR_WIFI_SSID = 50;
const int ADDR_WIFI_PASSWORD = 100;
const int ADDR_DEVICE_ID = 150;
const int ADDR_SAVED_MARKER = 220;
const uint8_t SAVED_MARKER = 10;

const unsigned long WIFI_TIMEOUT_MS = 10000;
const unsigned long REQUEST_INTERVAL_MS = 1000;
const unsigned long POLL_PAUSE_MS = 1005;
const unsigned long STEP_PAUSE_MS = 1000;
const unsigned long TRIGGER_RELEASE_MS = 100;

FirebaseAuth auth;
FirebaseConfig config;
bool signupOK = false;
unsigned long lastRequestMillis = 0;

String deviceId = "";
String pcPassword = "";
bool enterPassword = false;
bool armed = true;

void setup() {
  EEPROM.begin(EEPROM_SIZE);
  Serial.begin(9600);
  Serial2.begin(9600, SERIAL_8N1, PIN_UNO_RX, PIN_UNO_TX);
  delay(1000);
  pinMode(PIN_WIFI_STATUS, OUTPUT);

  String ssid = EEPROM.readString(ADDR_WIFI_SSID);
  String wifiPassword = EEPROM.readString(ADDR_WIFI_PASSWORD);
  connectWifi(ssid, wifiPassword);

  config.api_key = FIREBASE_API_KEY;
  config.database_url = FIREBASE_DATABASE_URL;

  if (Firebase.signUp(&config, &auth, "", "")) {
    Serial.println("Firebase sign-up OK");
    signupOK = true;
  } else {
    Serial.printf("Firebase sign-up failed: %s\n", config.signer.signupError.message.c_str());
  }

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  pinMode(PIN_TRIGGER_SECOND, OUTPUT);
  pinMode(PIN_TRIGGER_FIRST, OUTPUT);
}

void loop() {
  readSettingsFromSerial();

  fetchEnterPasswordFlag();
  delay(POLL_PAUSE_MS);
  fetchPcPassword();
  delay(POLL_PAUSE_MS);

  if (enterPassword && armed) {
    Serial.println("Unlock requested: sending the password to the Arduino");
    Serial2.println(pcPassword);
    delay(STEP_PAUSE_MS);

    digitalWrite(PIN_TRIGGER_FIRST, HIGH);
    delay(STEP_PAUSE_MS);

    digitalWrite(PIN_TRIGGER_SECOND, HIGH);
    delay(STEP_PAUSE_MS);

    armed = false;
  }

  digitalWrite(PIN_TRIGGER_FIRST, LOW);
  delay(TRIGGER_RELEASE_MS);
  digitalWrite(PIN_TRIGGER_SECOND, LOW);
  delay(TRIGGER_RELEASE_MS);

  if (enterPassword) {
    clearEnterPasswordFlag();
  }
}

void connectWifi(const String& ssid, const String& wifiPassword) {
  Serial.println("Connecting to Wi-Fi network: " + ssid);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), wifiPassword.c_str());

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(1000);

    if (WiFi.status() == WL_CONNECTED) {
      digitalWrite(PIN_WIFI_STATUS, HIGH);
      break;
    }
    digitalWrite(PIN_WIFI_STATUS, LOW);

    if (millis() > WIFI_TIMEOUT_MS) {
      break;
    }
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Wi-Fi connected. Local IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Wi-Fi not connected");
  }
}

void readSettingsFromSerial() {
  if (Serial.available()) {
    String input = Serial.readString();
    EEPROM.writeString(ADDR_RAW_INPUT, input);
    EEPROM.commit();

    String ssid = "";
    String wifiPassword = "";
    String newDeviceId = "";

    int field = 0;
    for (int i = 0; i < input.length(); i++) {
      if (input[i] == '#') {
        field++;
        i++;
      }
      if (field == 0) {
        ssid += String(input[i]);
      }
      if (field == 1) {
        wifiPassword += String(input[i]);
      }
      if (field == 2 && input[i] != ' ') {
        newDeviceId += String(input[i]);
      }
      if (field > 2) {
        break;
      }
    }

    EEPROM.writeString(ADDR_WIFI_SSID, ssid);
    EEPROM.writeString(ADDR_WIFI_PASSWORD, wifiPassword);
    EEPROM.writeString(ADDR_DEVICE_ID, newDeviceId);
    EEPROM.write(ADDR_SAVED_MARKER, SAVED_MARKER);
    EEPROM.commit();

    Serial.println("Settings saved. Wi-Fi network: " + ssid);
  }

  deviceId = EEPROM.readString(ADDR_DEVICE_ID);
}

String devicePath(const String& field) {
  return "Devices/" + deviceId + "/" + field;
}

bool canSendRequest() {
  if (!Firebase.ready() || !signupOK) {
    return false;
  }
  if (lastRequestMillis != 0 && (millis() - lastRequestMillis) <= REQUEST_INTERVAL_MS) {
    return false;
  }
  lastRequestMillis = millis();
  return true;
}

void logFailure(const String& path, FirebaseData& db) {
  Serial.println("Firebase request failed: " + path);
  Serial.println("Reason: " + db.errorReason());
}

void fetchEnterPasswordFlag() {
  String path = devicePath("enterPassword");
  FirebaseData db;

  if (!canSendRequest()) {
    return;
  }
  if (Firebase.RTDB.getBool(&db, path)) {
    enterPassword = db.to<bool>();
    Serial.println("enterPassword: " + String(enterPassword));
  } else {
    logFailure(path, db);
  }
}

void fetchPcPassword() {
  String path = devicePath("pcPassword");
  FirebaseData db;

  if (!canSendRequest()) {
    return;
  }

  if (Firebase.RTDB.getBool(&db, path)) {
    pcPassword = db.to<String>();
    Serial.println("pcPassword received");
  } else {
    logFailure(path, db);
  }
}

void clearEnterPasswordFlag() {
  String path = devicePath("enterPassword");
  FirebaseData db;

  if (!canSendRequest()) {
    return;
  }
  if (Firebase.RTDB.setBool(&db, path, false)) {
    Serial.println("enterPassword cleared");
  } else {
    logFailure(path, db);
  }
  armed = true;
}
