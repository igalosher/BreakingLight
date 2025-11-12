# Quick Installation Guide

## Prerequisites
- M5Stack ATOM Matrix device
- USB-C cable
- Arduino IDE (recommended) or PlatformIO

## Quick Steps (Arduino IDE)

1. **Install Arduino IDE** (if needed)
   - Download: https://www.arduino.cc/en/software

2. **Add ESP32 Board Support**
   - File > Preferences
   - Additional Boards Manager URLs:
     ```
     https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
     ```
   - Tools > Board > Boards Manager
   - Search "ESP32" → Install "esp32 by Espressif Systems"

3. **Install Libraries**
   - Sketch > Include Library > Manage Libraries
   - Install: **M5Atom** (by M5Stack)
   - Install: **FastLED** (by FastLED)

4. **Connect Device**
   - Connect M5Stack ATOM Matrix via USB-C
   - Note the COM port (e.g., COM3, COM4)

5. **Configure & Upload**
   - Open `m5stack_matrix_random.ino`
   - Tools > Board > ESP32 Arduino > M5Stack-ATOM
   - Tools > Port > (select your COM port)
   - Click Upload button (→)

6. **Enjoy!**
   - LEDs will start showing random colors every second!

## Troubleshooting

- **Port not showing**: Install USB drivers for ESP32
- **Upload fails**: Hold BOOT button while clicking Upload
- **LEDs too bright/dim**: Adjust `BRIGHTNESS` value in code (line 6)
- **Colors change too fast/slow**: Adjust `delay(1000)` value in code (line 41)

