# Smart Assistive Band — Caregiver Dashboard Prototype

A college assistive technology project that brings heart rate, movement, sound level, and light level together in a caregiver dashboard. The dashboard displays current readings, trend charts, recent alerts, and a schematic location panel.

[Open the live demo](https://meherthakkar.github.io/AUTISM-EMOTION-ASSISTANCE-DEVICE/)

## Hardware and accessories

| Part | Role |
| --- | --- |
| STM32 Black Pill | Main microcontroller board used in the project prototype. |
| ESP32 development board | Board used for the sensor readings and the documented USB serial firmware. |
| Heart-rate sensor | Provides pulse readings. |
| Movement | Shown in the dashboard demo. |
| Sound sensor | Provides a sound-level reading. |
| Light sensor | Provides ambient-light readings. |
| USB data cable | Connects the ESP32 to the laptop for serial communication. |
| Laptop with desktop Chrome or Edge | Displays the dashboard and connects to the serial port. |

The dashboard location panel is schematic and can display coordinates when compatible firmware supplies them.

## ESP32 DevKit V1 wiring

[ESP32 DevKit V1 board pinout by Renzo Mischianti](https://mischianti.org/doit-esp32-dev-kit-v1-high-resolution-pinout-and-specs/). Use the diagram to locate the board pins, then follow the project-specific connections below.

The STM32 Black Pill is the main project board. This pinout applies to the ESP32 version. The STM32 pinout and firmware are pending documentation.

| Module or accessory | ESP32 connection |
| --- | --- |
| MAX30102 pulse sensor | SDA → GPIO 21, SCL → GPIO 22, GND → GND. Check whether the breakout supports 3.3 V on VIN. |
| MAX4466 microphone module | OUT → GPIO 34, GND → GND. Check whether the breakout supports 3.3 V on VCC. |
| Digital LDR module | DO → GPIO 35, VCC → 3.3 V, GND → GND. |
| GSR module | OUT → GPIO 32, GND → GND. Power as specified by the module and limit its output to 3.3 V at the ESP32 pin. |
| SOS push button | GPIO 25 to GND. The sketch enables the internal pull-up. |
| LED and 220 Ω resistor | GPIO 27 through 220 Ω to the anode, cathode to GND. |
| 5 V buzzer, 2N2222 and 1 kΩ resistor | GPIO 26 through 1 kΩ to base, emitter to GND, collector to buzzer negative, buzzer positive to regulated 5 V. Tie the supply ground to ESP32 GND. |

Check the transistor datasheet for its pin order. For a magnetic buzzer, fit a flyback diode across the buzzer with the cathode at +5 V and the anode at the collector. ESP32 GPIO signals must stay within 3.3 V logic levels.

## ESP32 firmware

The [ESP32 Arduino sketch](ESP32_Assistance_Device.ino) uses the ESP32 Arduino board package and the SparkFun MAX3010x library for the MAX30102 and heart-rate helper. Save the sketch in a folder named `ESP32_Assistance_Device` before opening it in the Arduino IDE. Select the board and USB port, upload the sketch, and open Serial Monitor at 115200 baud. The sketch prints pulse, sound variation, digital light status, and GSR readings. It also controls the LED and buzzer for on-device warnings and manual SOS.

The supplied sketch currently sends human-readable serial logs. Live dashboard readings require firmware that sends one JSON object per line in the format shown under **Settings**. This sketch also has no movement sensor or GPS input. The public dashboard can still be demonstrated using its simulated readings.

## Run the dashboard

- **Demo** — Open the public link. The page starts with simulated readings, so the hardware is optional for a walkthrough.
- **Local** — Open [`index.html`](index.html) in a browser, or open the project folder in VS Code and preview the HTML file.
- **ESP32 Serial Monitor** — Connect the ESP32 with a USB data cable and run the supplied sketch. Open Arduino Serial Monitor at 115200 baud to show the sensor readings and on-device alert messages.
- **Live browser readings** — This mode requires firmware that sends one JSON object per line at 115200 baud. The dashboard’s **Settings** tab shows the expected fields. With compatible firmware, close Serial Monitor, open the dashboard in Chrome or Edge, click **Connect device (USB)**, and select the ESP32 port.

## How it works

The microcontroller firmware collects sensor readings. The dashboard JavaScript either generates demo readings or reads the JSON stream from the connected board. It updates the charts and compares values against configured thresholds. A combined heart-rate and movement alert gives the caregiver a reason to check in. The prototype is intended for assistive monitoring.

The dashboard uses plain HTML, CSS, and JavaScript in a single file. GitHub Pages serves that file from the root of the `main` branch. The public link opens independently of the project laptop. Live readings are available to the browser connected to the board by USB.

## Project status

The hosted demo has been verified. ESP32 wiring and source are documented above. Physical hardware testing, dashboard JSON integration, and STM32 build details are pending verification.
