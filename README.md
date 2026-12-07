# Smart Assistive Band — Caregiver Dashboard Prototype

A college assistive technology project that brings heart rate, movement, sound level, and light level together in a caregiver dashboard. The dashboard displays current readings, trend charts, recent alerts, and a schematic location panel.

[Open the live demo](https://meherthakkar.github.io/AUTISM-EMOTION-ASSISTANCE-DEVICE/)

## Hardware and accessories

| Part | Role |
| --- | --- |
| STM32 Black Pill | Main microcontroller board used in the project prototype. |
| ESP32 development board | Board used for the dashboard readings and an alternative for sending sensor data over USB serial. |
| Heart-rate sensor | Provides pulse readings. |
| Motion sensor | Provides movement readings. |
| Sound sensor | Provides a sound-level reading. |
| Light sensor | Provides ambient-light readings. |
| USB data cable | Connects the ESP32 to the laptop for serial communication. |
| Laptop with desktop Chrome or Edge | Displays the dashboard and connects to the serial port. |

The exact board variants, sensor module numbers, wiring, and other build accessories are pending confirmation. The location panel is schematic. It can display coordinates when the connected firmware supplies them.

## Run the dashboard

- **Demo** — Open the public link. The page starts with simulated readings, so the hardware is optional for a walkthrough.
- **Local** — Open [`index.html`](index.html) in a browser, or open the project folder in VS Code and preview the HTML file.
- **ESP32 USB** — Use Chrome or Edge, connect the ESP32 with a USB data cable, and close any serial monitor using the same port. Click **Connect device (USB)** and select the board’s port. The firmware needs to send one JSON object per line at 115200 baud. The dashboard’s **Settings** section shows the expected format. When connected, the dashboard switches to **Live · USB**.

## How it works

The microcontroller firmware collects sensor readings. The dashboard JavaScript either generates demo readings or reads the JSON stream from the connected board. It updates the charts and compares values against configured thresholds. A combined heart-rate and movement alert gives the caregiver a reason to check in. The prototype is intended for assistive monitoring.

The dashboard uses plain HTML, CSS, and JavaScript in a single file. GitHub Pages serves that file from the root of the `main` branch. The public link opens independently of the project laptop. Live readings are available to the browser connected to the board by USB.

## Project status

The hosted demo has been verified. Live sensor testing, board-specific build instructions, and firmware source are pending documentation.
