# Upload Guide for M5Stack Matrix

## Step 1: Connect Your Device

1. **Connect M5Stack ATOM Matrix to your computer** using a USB-C cable
2. **Power on the device** (if it has a power button)
3. **Check if Windows recognizes the device:**
   - Open Device Manager (Win + X, then Device Manager)
   - Look for "Ports (COM & LPT)" or "USB Serial Port"
   - Note the COM port number (e.g., COM3, COM4)

## Step 2: Choose Your Upload Method

### Method A: Using Arduino IDE (Recommended for Beginners)

#### Install Arduino IDE:
1. Download Arduino IDE from: https://www.arduino.cc/en/software
2. Install it (standard installation)

#### Setup ESP32 Support:
1. Open Arduino IDE
2. Go to **File > Preferences**
3. In "Additional Boards Manager URLs", add:
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
4. Click OK
5. Go to **Tools > Board > Boards Manager**
6. Search for "ESP32"
7. Install "esp32 by Espressif Systems" (this may take several minutes)

#### Install Required Libraries:
1. Go to **Sketch > Include Library > Manage Libraries**
2. Search for "M5Atom" and install "M5Atom by M5Stack"
3. Search for "FastLED" and install "FastLED by FastLED"

#### Upload the Sketch:
1. Open `m5stack_matrix_random.ino` in Arduino IDE
2. Go to **Tools > Board > ESP32 Arduino > M5Stack-ATOM**
3. Go to **Tools > Port** and select your COM port (e.g., COM3)
4. Click the **Upload button** (→) or press **Ctrl+U**
5. Wait for compilation and upload (may take 1-2 minutes the first time)
6. If upload fails, try holding the **BOOT button** on the device while clicking Upload

### Method B: Using PlatformIO (VS Code Extension)

#### If you have VS Code with PlatformIO extension:
1. Open VS Code
2. Open the project folder: `C:\Users\Igal Osher Levin\m5stack-matrix-random`
3. Click the PlatformIO icon in the sidebar
4. Click "Upload" (→) button in the PlatformIO toolbar
5. Select the correct port when prompted

#### If PlatformIO CLI is installed:
```powershell
cd "C:\Users\Igal Osher Levin\m5stack-matrix-random"
pio run -t upload
```

### Method C: Using PlatformIO Core (Command Line)

#### Install PlatformIO Core:
1. Install Python from: https://www.python.org/downloads/
2. Install PlatformIO Core:
   ```powershell
   pip install platformio
   ```

#### Upload:
```powershell
cd "C:\Users\Igal Osher Levin\m5stack-matrix-random"
pio run -t upload
```

## Step 3: Verify Upload

After successful upload:
- The device should automatically restart
- All 25 LEDs should start displaying random colors
- Colors change every 1 second

## Troubleshooting

### Port Not Showing:
- Install ESP32 USB drivers: https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers
- Try a different USB cable
- Check Device Manager for unknown devices

### Upload Fails:
- **Hold the BOOT button** on the M5Stack while clicking Upload
- Try lowering the upload speed: Tools > Upload Speed > 115200
- Disconnect and reconnect the USB cable
- Try a different USB port (preferably USB 2.0)

### Compilation Errors:
- Make sure all libraries are installed (M5Atom and FastLED)
- Make sure ESP32 board support is installed
- Try restarting Arduino IDE

### Device Not Responding:
- Press the RESET button on the device
- Check if the USB cable supports data (not just charging)
- Verify the device is powered on

## Quick Check List

- [ ] Device connected via USB-C
- [ ] COM port visible in Device Manager
- [ ] Arduino IDE installed (or PlatformIO)
- [ ] ESP32 board support installed
- [ ] M5Atom library installed
- [ ] FastLED library installed
- [ ] Correct board selected (M5Stack-ATOM)
- [ ] Correct COM port selected
- [ ] Sketch uploaded successfully
- [ ] LEDs displaying random colors

## Need More Help?

- M5Stack Documentation: https://docs.m5stack.com/
- M5Stack Community: https://community.m5stack.com/
- FastLED Documentation: https://fastled.io/


