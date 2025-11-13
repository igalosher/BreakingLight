#include <M5Atom.h>
#include <FastLED.h>
#include <math.h>

#define NUM_LEDS 25        // ATOM Matrix has 5x5 = 25 LEDs
#define DATA_PIN 27        // Data pin for WS2812 LEDs on ATOM Matrix

// Brightness levels
#define BRIGHTNESS_NORMAL 77     // 30% brightness (77/255)
#define BRIGHTNESS_BRAKING 255   // 100% brightness when braking
#define BRIGHTNESS_AFTER_BRAKE BRIGHTNESS_NORMAL
#define BRIGHTNESS_TURN 255      // 100% brightness for turn signals

// Braking detection parameters
#define BRAKE_DEBOUNCE_MS 50     // Minimum time between state changes (ms)
#define BRAKE_HOLD_MS 2000       // Minimum brake indicator hold time (ms)
#define SMOOTHING_SAMPLES 10     // Number of samples for smoothing - increased for better filtering
#define BRAKE_CONFIRM_COUNT 3    // Number of consecutive detections needed to confirm braking
#define VIBRATION_FILTER 0.15    // Maximum change considered as vibration (g-force)

// Tolerance adjustment (1-10)
#define TOLERANCE_MIN 1
#define TOLERANCE_MAX 10
#define TOLERANCE_DISPLAY_MS 1000  // Display tolerance number for 1 second when changed

// Turn signal parameters
// Angle range: atan2 returns -180° to +180°, but for head tilt we typically see -90° to +90°
// 0° = straight, negative = left tilt, positive = right tilt
#define TILT_ACTIVATE_THRESHOLD 35.0  // Degrees of tilt to activate turn signal
#define TILT_RELEASE_THRESHOLD 20.0   // Degrees to drop below before resetting tilt detection
#define TURN_SIGNAL_DURATION 10000  // Turn signal active for 10 seconds (ms)
#define TURN_FLASH_INTERVAL 500     // Flash every 0.5 seconds (ms)

CRGB leds[NUM_LEDS];

// Accelerometer data
float accX = 0, accY = 0, accZ = 0;
float accX_prev = 0, accY_prev = 0, accZ_prev = 0;

// Braking state
bool isBraking = false;
unsigned long lastBrakeChange = 0;
unsigned long brakeHoldUntil = 0;
unsigned long brakeReleaseTime = 0;
uint8_t currentBrightness = BRIGHTNESS_NORMAL;

// Turn signal state
enum TurnSignalState {
    TURN_NONE,
    TURN_LEFT,
    TURN_RIGHT
};
TurnSignalState turnSignal = TURN_NONE;
unsigned long turnSignalStartTime = 0;
bool turnSignalFlashState = false;
unsigned long lastTurnFlash = 0;
bool wasTilted = false;  // Track if we were tilted in previous loop to detect transitions
float rollAngleFiltered = 0.0f;
bool rollFilterInitialized = false;

// Smoothing buffer
float accBuffer[SMOOTHING_SAMPLES];
int bufferIndex = 0;

// Brake detection state
int brakeConfirmCount = 0;  // Counter for consecutive brake detections
float baselineAccel = 0.0f;  // Baseline acceleration to filter out constant vibrations
bool baselineCalibrated = false;
unsigned long baselineCalibrationTime = 0;
#define BASELINE_CALIBRATION_MS 2000  // Time to calibrate baseline (2 seconds after startup)

// Tolerance adjustment state
int currentTolerance = 1;  // Start at tolerance level 1
float currentBrakeThreshold = 0.0f;  // Current brake threshold based on tolerance
unsigned long toleranceDisplayStart = 0;  // When tolerance number display started
bool showingTolerance = false;  // Whether currently displaying tolerance number

void fillColor(const CRGB& color) {
    for (int i = 0; i < NUM_LEDS; i++) {
        leds[i] = color;
    }
}

// Arrow patterns for 5x5 matrix
// Left arrow pattern (points left)
const bool leftArrow[25] = {
    0, 0, 1, 0, 0,  // Row 0
    0, 1, 1, 0, 0,  // Row 1
    1, 1, 1, 1, 1,  // Row 2 (center with arrowhead)
    0, 1, 1, 0, 0,  // Row 3
    0, 0, 1, 0, 0   // Row 4
};

// Right arrow pattern (points right)
const bool rightArrow[25] = {
    0, 0, 1, 0, 0,  // Row 0
    0, 0, 1, 1, 0,  // Row 1
    1, 1, 1, 1, 1,  // Row 2 (center with arrowhead)
    0, 0, 1, 1, 0,  // Row 3
    0, 0, 1, 0, 0   // Row 4
};

void drawLeftArrow() {
    for (int i = 0; i < NUM_LEDS; i++) {
        if (leftArrow[i]) {
            leds[i] = CRGB(0, 255, 0);  // Green
        } else {
            leds[i] = CRGB(255, 0, 0);  // Red (brake light background)
        }
    }
}

void drawRightArrow() {
    for (int i = 0; i < NUM_LEDS; i++) {
        if (rightArrow[i]) {
            leds[i] = CRGB(0, 255, 0);  // Green
        } else {
            leds[i] = CRGB(255, 0, 0);  // Red (brake light background)
        }
    }
}

void drawRedAll() {
    fillColor(CRGB(255, 0, 0));  // Red
}

// Map tolerance level (1-10) to brake threshold (g-force)
// Tolerance 1 = most sensitive (0.15), Tolerance 10 = least sensitive (0.40)
float getBrakeThresholdFromTolerance(int tolerance) {
    // Linear mapping: 1 -> 0.15, 10 -> 0.40
    float minThreshold = 0.15f;
    float maxThreshold = 0.40f;
    return minThreshold + (maxThreshold - minThreshold) * (tolerance - 1) / 9.0f;
}

// Number patterns for 5x5 matrix (0-9)
// Each number is stored as a 25-bit pattern (5x5 grid)
const bool numberPatterns[10][25] = {
    // 0
    {1,1,1,1,1, 1,0,0,0,1, 1,0,0,0,1, 1,0,0,0,1, 1,1,1,1,1},
    // 1
    {0,0,1,0,0, 0,1,1,0,0, 0,0,1,0,0, 0,0,1,0,0, 0,1,1,1,0},
    // 2
    {1,1,1,1,1, 0,0,0,0,1, 1,1,1,1,1, 1,0,0,0,0, 1,1,1,1,1},
    // 3
    {1,1,1,1,1, 0,0,0,0,1, 1,1,1,1,1, 0,0,0,0,1, 1,1,1,1,1},
    // 4
    {1,0,0,0,1, 1,0,0,0,1, 1,1,1,1,1, 0,0,0,0,1, 0,0,0,0,1},
    // 5
    {1,1,1,1,1, 1,0,0,0,0, 1,1,1,1,1, 0,0,0,0,1, 1,1,1,1,1},
    // 6
    {1,1,1,1,1, 1,0,0,0,0, 1,1,1,1,1, 1,0,0,0,1, 1,1,1,1,1},
    // 7
    {1,1,1,1,1, 0,0,0,0,1, 0,0,0,1,0, 0,0,1,0,0, 0,1,0,0,0},
    // 8
    {1,1,1,1,1, 1,0,0,0,1, 1,1,1,1,1, 1,0,0,0,1, 1,1,1,1,1},
    // 9
    {1,1,1,1,1, 1,0,0,0,1, 1,1,1,1,1, 0,0,0,0,1, 1,1,1,1,1}
};

void drawNumber(int num) {
    // Clear all LEDs first
    fillColor(CRGB(0, 0, 0));  // Black/off
    
    if (num >= 0 && num <= 9) {
        // Draw the number pattern in white/cyan
        for (int i = 0; i < NUM_LEDS; i++) {
            if (numberPatterns[num][i]) {
                leds[i] = CRGB(0, 255, 255);  // Cyan for visibility
            }
        }
    } else if (num == 10) {
        // For 10, show "1" on left (column 1) and "0" on right (columns 3-4)
        for (int row = 0; row < 5; row++) {
            // Draw "1" - vertical line in column 1
            leds[row * 5 + 1] = CRGB(0, 255, 255);
            
            // Draw "0" - box outline in columns 3-4
            if (row == 0 || row == 4) {
                // Top and bottom rows - full width
                leds[row * 5 + 3] = CRGB(0, 255, 255);
                leds[row * 5 + 4] = CRGB(0, 255, 255);
            } else {
                // Middle rows - left and right edges only
                leds[row * 5 + 3] = CRGB(0, 255, 255);  // Left edge
                leds[row * 5 + 4] = CRGB(0, 255, 255);  // Right edge
            }
        }
    }
}

void setup() {
    // Initialize M5Atom with IMU
    M5.begin(true, false, true);
    
    // Initialize IMU (MPU6886)
    M5.IMU.Init();
    
    // Initialize FastLED
    FastLED.addLeds<WS2812, DATA_PIN, GRB>(leds, NUM_LEDS);
    FastLED.setBrightness(BRIGHTNESS_NORMAL);

    // Startup sequence: flash red 5 times, fading from 100% to regular brightness each time
    for (int i = 0; i < 5; i++) {
        drawRedAll();
        FastLED.setBrightness(BRIGHTNESS_BRAKING);  // Start at 100% brightness
        FastLED.show();
        delay(1000);
        FastLED.setBrightness(BRIGHTNESS_NORMAL);  // Fade to regular brightness
        FastLED.show();
        delay(200);
    }
    
    // Initialize smoothing buffer
    for (int i = 0; i < SMOOTHING_SAMPLES; i++) {
        accBuffer[i] = 0;
    }
    
    // Initialize baseline calibration
    baselineCalibrated = false;
    baselineCalibrationTime = millis();
    
    // Initialize tolerance and brake threshold
    currentTolerance = 1;
    currentBrakeThreshold = getBrakeThresholdFromTolerance(currentTolerance);
    
    delay(500);
}

void loop() {
    M5.update();
    
    unsigned long currentTime = millis();
    
    // ========== BUTTON HANDLING - TOLERANCE ADJUSTMENT ==========
    if (M5.Btn.wasPressed()) {
        // Increment tolerance
        currentTolerance++;
        if (currentTolerance > TOLERANCE_MAX) {
            currentTolerance = TOLERANCE_MIN;  // Wrap around to 1
        }
        
        // Update brake threshold based on new tolerance
        currentBrakeThreshold = getBrakeThresholdFromTolerance(currentTolerance);
        
        // Show tolerance number for 1 second
        showingTolerance = true;
        toleranceDisplayStart = currentTime;
        drawNumber(currentTolerance);
        FastLED.setBrightness(BRIGHTNESS_BRAKING);  // Full brightness for visibility
        FastLED.show();
    }
    
    // Check if we should stop showing tolerance number
    if (showingTolerance && (currentTime - toleranceDisplayStart >= TOLERANCE_DISPLAY_MS)) {
        showingTolerance = false;
    }
    
    // If showing tolerance, skip the rest of the loop (but still update M5)
    if (showingTolerance) {
        delay(10);
        return;
    }
    
    // Store previous values BEFORE reading new ones
    accX_prev = accX;
    accY_prev = accY;
    accZ_prev = accZ;
    
    // Read accelerometer data
    M5.IMU.getAccelData(&accX, &accY, &accZ);
    
    // ========== TURN SIGNAL DETECTION ==========
    // Calculate roll angle (left/right tilt)
    // Device is vertical with USB at bottom:
    // - X-axis: left/right
    // - Y-axis: forward/back
    // - Z-axis: up/down (vertical)
    // For left/right tilt (roll), we rotate around Y-axis relative to gravity.
    float denominator = sqrtf(accY * accY + accZ * accZ);
    if (denominator == 0.0f) {
        denominator = 0.0001f;  // Prevent division by zero
    }
    // Roll = atan2(accX, sqrt(accY^2 + accZ^2)) gives tilt angle in degrees (≈ -90 to +90 in practice)
    // When straight: rollAngle ≈ 0°
    // When tilted left: rollAngle < 0 (negative)
    // When tilted right: rollAngle > 0 (positive)
    float rollAngle = atan2f(accX, denominator) * 180.0f / PI;
    
    // Low-pass filter roll angle to reduce jitter
    if (!rollFilterInitialized) {
        rollAngleFiltered = rollAngle;
        rollFilterInitialized = true;
    } else {
        rollAngleFiltered = (rollAngleFiltered * 0.85f) + (rollAngle * 0.15f);
    }
    
    float absFiltered = fabsf(rollAngleFiltered);
    bool aboveActivate = absFiltered >= TILT_ACTIVATE_THRESHOLD;
    bool aboveRelease = absFiltered >= TILT_RELEASE_THRESHOLD;
    
    bool wasTiltedPrev = wasTilted;
    bool tiltActiveNow = wasTiltedPrev ? aboveRelease : aboveActivate;
    bool justActivated = (!wasTiltedPrev) && aboveActivate;
    
    if (justActivated) {
        if (rollAngleFiltered < -TILT_ACTIVATE_THRESHOLD) {
            turnSignal = TURN_LEFT;
            turnSignalStartTime = currentTime;
            turnSignalFlashState = true;
            lastTurnFlash = currentTime;
        } else if (rollAngleFiltered > TILT_ACTIVATE_THRESHOLD) {
            turnSignal = TURN_RIGHT;
            turnSignalStartTime = currentTime;
            turnSignalFlashState = true;
            lastTurnFlash = currentTime;
        }
    } else if (tiltActiveNow && turnSignal != TURN_NONE) {
        if (rollAngleFiltered < -TILT_ACTIVATE_THRESHOLD && turnSignal == TURN_RIGHT) {
            turnSignal = TURN_LEFT;
            turnSignalStartTime = currentTime;
            turnSignalFlashState = true;
            lastTurnFlash = currentTime;
        } else if (rollAngleFiltered > TILT_ACTIVATE_THRESHOLD && turnSignal == TURN_LEFT) {
            turnSignal = TURN_RIGHT;
            turnSignalStartTime = currentTime;
            turnSignalFlashState = true;
            lastTurnFlash = currentTime;
        }
    }
    
    wasTilted = tiltActiveNow;
    
    // Check if turn signal has timed out (10 seconds)
    if (turnSignal != TURN_NONE) {
        if (currentTime - turnSignalStartTime > TURN_SIGNAL_DURATION) {
            // Turn signal timeout - cancel it
            turnSignal = TURN_NONE;
        }
    }
    
    // ========== BRAKING DETECTION ==========
    // Calibrate baseline acceleration during first 2 seconds (when bike is stationary or moving smoothly)
    if (!baselineCalibrated && (currentTime - baselineCalibrationTime < BASELINE_CALIBRATION_MS)) {
        // During calibration, track the average acceleration to establish baseline
        static float calibrationSum = 0.0f;
        static int calibrationCount = 0;
        calibrationSum += accY;
        calibrationCount++;
        if (calibrationCount >= 50) {  // After 50 samples (~500ms at 10ms delay)
            baselineAccel = calibrationSum / calibrationCount;
            baselineCalibrated = true;
        }
    }
    
    // Estimate forward deceleration using Y-axis (forward/back direction when USB faces down)
    // Positive change in forward acceleration indicates deceleration (you feel pushed forward while braking)
    float forwardAccel = accY;
    
    // Remove baseline to filter out constant vibrations
    float adjustedAccel = forwardAccel;
    float adjustedAccelPrev = accY_prev;
    if (baselineCalibrated) {
        adjustedAccel = forwardAccel - baselineAccel;
        adjustedAccelPrev = accY_prev - baselineAccel;
    }
    
    float forwardChange = adjustedAccel - adjustedAccelPrev;
    
    // Only consider significant positive changes (deceleration), ignore small vibrations
    float decelChange = 0.0f;
    if (forwardChange > VIBRATION_FILTER) {  // Ignore changes smaller than vibration threshold
        decelChange = forwardChange;
    }
    
    // Add to smoothing buffer (deceleration only)
    accBuffer[bufferIndex] = decelChange;
    bufferIndex = (bufferIndex + 1) % SMOOTHING_SAMPLES;
    
    // Calculate average for smoothing
    float avgDecelChange = 0;
    for (int i = 0; i < SMOOTHING_SAMPLES; i++) {
        avgDecelChange += accBuffer[i];
    }
    avgDecelChange /= SMOOTHING_SAMPLES;
    
    // Detect braking - require sustained deceleration above threshold (using current tolerance setting)
    bool brakeDetected = (avgDecelChange > currentBrakeThreshold);
    
    // Require multiple consecutive detections to confirm braking (reduces false positives from vibrations)
    if (brakeDetected) {
        brakeConfirmCount++;
        if (brakeConfirmCount < BRAKE_CONFIRM_COUNT) {
            brakeDetected = false;  // Not enough confirmations yet
        }
    } else {
        brakeConfirmCount = 0;  // Reset counter if no detection
    }
    
    // Update braking state with debouncing and enforce hold
    if (currentTime - lastBrakeChange > BRAKE_DEBOUNCE_MS) {
        if (brakeDetected) {
            if (!isBraking) {
                isBraking = true;
                currentBrightness = BRIGHTNESS_BRAKING;
                brakeConfirmCount = 0;  // Reset counter when braking activates
            }
            brakeHoldUntil = currentTime + BRAKE_HOLD_MS;
            lastBrakeChange = currentTime;
        } else {
            lastBrakeChange = currentTime;
        }
    }
    
    if (isBraking) {
        if (brakeDetected || currentTime < brakeHoldUntil) {
            currentBrightness = BRIGHTNESS_BRAKING;
        } else {
            isBraking = false;
            currentBrightness = BRIGHTNESS_AFTER_BRAKE;
            brakeReleaseTime = currentTime;
        }
    } else {
        if (currentBrightness == BRIGHTNESS_AFTER_BRAKE) {
            if (currentTime - brakeReleaseTime > 1000) {
                currentBrightness = BRIGHTNESS_NORMAL;
            }
        } else {
            currentBrightness = BRIGHTNESS_NORMAL;
        }
    }
    
    // ========== DISPLAY LOGIC ==========
    // Priority: Turn signal > Brake > Normal
    if (turnSignal != TURN_NONE && (currentTime - turnSignalStartTime <= TURN_SIGNAL_DURATION)) {
        // Turn signal is active - flash every 0.5 seconds
        if (currentTime - lastTurnFlash >= TURN_FLASH_INTERVAL) {
            turnSignalFlashState = !turnSignalFlashState;
            lastTurnFlash = currentTime;
        }
        
        // Draw turn signal arrow if flashing state is ON
        if (turnSignalFlashState) {
            if (turnSignal == TURN_LEFT) {
                drawLeftArrow();
            } else if (turnSignal == TURN_RIGHT) {
                drawRightArrow();
            }
            FastLED.setBrightness(BRIGHTNESS_TURN);
        } else {
            // Flash OFF - show red brake lights
            drawRedAll();
            if (isBraking) {
                FastLED.setBrightness(BRIGHTNESS_BRAKING);
            } else {
                FastLED.setBrightness(currentBrightness);
            }
        }
    } else {
        // No turn signal - show normal brake lights
        drawRedAll();
        if (isBraking) {
            FastLED.setBrightness(BRIGHTNESS_BRAKING);
        } else {
            FastLED.setBrightness(currentBrightness);
        }
    }
    
    // Update the LED display
    FastLED.show();
    
    // Small delay for stability
    delay(10);
}
