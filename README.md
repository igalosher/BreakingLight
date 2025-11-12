# M5Stack Matrix Random Colors

This program sets all LEDs on the M5Stack ATOM Matrix to a random color every 1 second.

## Hardware Requirements

- M5Stack ATOM Matrix (5x5 LED matrix with 25 WS2812 LEDs)

## Software Requirements

- PlatformIO IDE or Arduino IDE
- M5Atom library
- FastLED library

## Installation

### Using PlatformIO

1. Install PlatformIO if you haven't already
2. Open this project in PlatformIO
3. Connect your M5Stack ATOM Matrix via USB-C cable
4. Run `pio run -t upload` to compile and upload the program
5. Run `pio device monitor` to see serial output (optional)

### Using Arduino IDE (Easiest Method)

1. **Install Arduino IDE** (if not already installed)
   - Download from: https://www.arduino.cc/en/software

2. **Add ESP32 Board Support**
   - Open Arduino IDE
   - Go to File > Preferences
   - In "Additional Boards Manager URLs", add:
     ```
     https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
     ```
   - Go to Tools > Board > Boards Manager
   - Search for "ESP32" and install "esp32 by Espressif Systems"

3. **Install Required Libraries**
   - Go to Sketch > Include Library > Manage Libraries
   - Install the following libraries:
     - **M5Atom** by M5Stack
     - **FastLED** by FastLED

4. **Configure Board Settings**
   - Connect your M5Stack ATOM Matrix via USB-C cable
   - Go to Tools > Board > ESP32 Arduino > M5Stack-ATOM
   - Select the correct port: Tools > Port > (your COM port, e.g., COM3, COM4)

5. **Upload the Sketch**
   - Open `m5stack_matrix_random.ino` in Arduino IDE
   - Click the Upload button (→) or press Ctrl+U
   - Wait for compilation and upload to complete
   - The LEDs should start displaying random colors!

## How It Works

- The program initializes the 25 LEDs on the ATOM Matrix
- Every second, it generates a random RGB color
- All LEDs are set to the same random color simultaneously
- The process repeats indefinitely

## Configuration

You can adjust the following in `src/main.cpp`:

- `BRIGHTNESS`: Change the LED brightness (0-255). Lower values prevent overheating.
- `delay(1000)`: Change the update interval (in milliseconds)

## Notes

- The brightness is set to 50 to prevent overheating as recommended by M5Stack
- Random seed is initialized from analog pin 0 for better randomness
- All 25 LEDs display the same color at once

