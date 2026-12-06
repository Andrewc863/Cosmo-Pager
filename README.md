# Cosmo Pager

A custom ESP32-based pager with T9 texting, MQTT messaging, an OLED display, buzzer alerts, and custom pixel‑art animations created in Piskel. This project is fully open‑source and designed to be built as a clean, soldered, finished device inside a 3D‑printed enclosure.

## ✨ Features
- T9 keypad input system
- MQTT messaging (send + receive)
- OLED UI with menus, alerts, and animations
- Passive buzzer notifications
- Custom pixel art made in Piskel
- Fully working Wokwi simulation
- Designed for a clean soldered final build

## 🛠️ Hardware (requested from Hack Club)
- ESP32 DevKit
- 0.96" OLED (I2C)
- 4x4 membrane keypad
- Passive buzzer
- Jumper wires
- Heat‑shrink tubing
- Solder + soldering iron
- 3D‑printed case (custom)

## 🎨 Pixel Art (Piskel)
All screen graphics were created in Piskel and exported as PNGs.  
These are stored in the `/assets` folder and converted into byte arrays for the OLED.
# Wiring diagram for cosmo-pager 
<img width="545" height="495" alt="image" src="https://github.com/user-attachments/assets/a5b2892b-4d16-4f77-bdb1-e738fa4f6d5c" />

This project uses off‑the‑shelf modules (ESP32, OLED, keypad) and does not require a custom PCB.\

CAD files will be added after the enclosure design is completed.
