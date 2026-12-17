# IoT-Based Password Typist (Unlocking a PC Remotely)

A microcontroller and IoT system that powers on a computer remotely and unlocks it by typing the password as a USB keyboard, controlled from an Android app.

![The device in its enclosure, placed in front of a laptop showing the Windows lock screen](Microcontroller_Device.jpg)

*The device in its enclosure: the Arduino UNO (left) and the ESP32 board (right), with a green status LED on top, in front of the locked PC.*

## Overview

A sudden power loss or a locked screen cuts off remote use of a computer. This device solves both problems:

- **Power on:** it turns the PC on with a mechanical push of the power button.
- **Unlock:** it is connected to the PC over USB and enters the password as keyboard input, at any time.
- **Monitor:** an Android app sends the commands and shows the device status.

The parts are widely available and the device uses little power.

## Objectives

1. Design and build a microcontroller and IoT-based system that can turn on a computer remotely.
2. Develop a password input system controlled by the microcontroller.

## How it works

The system has three components.

| Component | Role |
|---|---|
| **Arduino UNO (USB HID device)** | Programmed as a Human Interface Device. It emulates a keyboard and types the password into the PC. |
| **ESP32 development board** | The wireless bridge. It reads the password from a cloud database (Firebase) and passes it to the Arduino over a serial link. |
| **PC Remote App (Android)** | The user's remote control. It sends the password to the cloud database. |

### Workflow

1. The user enters a password in the PC Remote App.
2. The app writes the password to the cloud database (Firebase).
3. The ESP32 fetches the password from the database and sends it to the Arduino UNO over serial.
4. The Arduino UNO emulates keyboard input and types the password on the connected PC.

```
PC Remote App  -->  Firebase  -->  ESP32  --serial-->  Arduino UNO (HID)  --USB-->  PC
```

## Tech stack

| Part | Tools |
|---|---|
| Hardware | Arduino UNO (as USB HID), ESP32 development board |
| Cloud | Firebase |
| Android app | Kotlin, Jetpack Compose, Android Studio |

## Repository layout

| Path | What it is |
|---|---|
| [`firmware/Arduino_HID/Arduino_HID.ino`](firmware/Arduino_HID/Arduino_HID.ino) | Arduino UNO sketch. Receives the password from the ESP32 and types it on the PC as a USB keyboard. |
| [`firmware/ESP_Firebase_bluetooth/ESP_Firebase_bluetooth.ino`](firmware/ESP_Firebase_bluetooth/ESP_Firebase_bluetooth.ino) | ESP32 sketch. Connects to Wi-Fi, reads the unlock request and the password from Firebase, and passes the password to the Arduino. |
| [`firmware/ESP_Firebase_bluetooth/secrets.example.h`](firmware/ESP_Firebase_bluetooth/secrets.example.h) | Template for the Firebase API key and database URL used by the ESP32 sketch. |
| [`app/`](app) | PC Remote App, the Android application (Kotlin, Jetpack Compose). |

## Firmware

### Arduino UNO: `Arduino_HID.ino`

- **Pins:** D10 receives the password from the ESP32 (software serial). D8 is the trigger to type the password and press Enter. D9 is the trigger to press Space.
- **What it types:** up to the first 13 characters received: letters, digits, space and `! @ # % ^ & * ( )`.
- **USB keyboard:** the sketch writes 8-byte USB HID keyboard reports to its serial port, so the UNO's USB interface chip must run a HID keyboard firmware.
- **Library:** SoftwareSerial, included with the Arduino IDE.

### ESP32: `ESP_Firebase_bluetooth.ino`

- **Pins:** GPIO17 sends the password to the UNO (Serial2). GPIO4 and GPIO2 are the two trigger outputs to the UNO. GPIO19 is HIGH when Wi-Fi is connected.
- **Database:** it polls `Devices/<device id>/enterPassword` (boolean). When the app sets it to `true`, the ESP32 reads `Devices/<device id>/pcPassword`, sends it to the UNO, and sets the flag back to `false`.
- **Firebase settings:** copy `secrets.example.h` to `secrets.h` in the same folder and fill in your API key and database URL. `secrets.h` is not committed.
- **Wi-Fi and device ID:** send one line over the USB serial port at 9600 baud, then restart the board. The values are saved in EEPROM.

  ```
  <wifi name>#<wifi password>#<device id>
  ```

- **Libraries:** Firebase_ESP_Client, plus WiFi and EEPROM from the ESP32 board package.

<!-- Wiring between the boards: note here which ESP32 trigger pin (GPIO4, GPIO2) goes to which UNO pin (D8, D9). -->

## Running the Android app

1. Clone the repository:

   ```
   git clone https://github.com/aceC0der/Remote-PC-Controller.git
   ```

2. Open the project folder in Android Studio (**File > Open**).
3. Make sure the Android SDK is installed (**File > Project Structure > SDK Location**).
4. Let Gradle sync, then build with **Build > Make Project**.
5. Connect an Android device or start an emulator, then choose **Run > Run 'app'**.

## Course and team

- **Course:** CSE 3152, Microprocessor & Embedded Systems Sessional
- **Date:** 10 April 2023
- **Supervisor:** Atanu Shome, Assistant Professor, Computer Science & Engineering Discipline, Khulna University, Khulna, Bangladesh
- **Team:** Mridul Paul, Sheyum Hossain, Fatima Rahman (Electronics and Communication Engineering Discipline, Khulna University)
