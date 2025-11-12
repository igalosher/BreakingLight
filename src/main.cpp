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
#define BRAKE_THRESHOLD 0.08     // Acceleration threshold for braking detection (g-force)
#define BRAKE_DEBOUNCE_MS 30     // Minimum time between state changes (ms)
#define BRAKE_HOLD_MS 2000       // Minimum brake indicator hold time (ms)
#define SMOOTHING_SAMPLES 3      // Number of samples for smoothing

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

void setup() {
    // Initialize M5Atom with IMU
    M5.begin(true, false, true);
    
    // Initialize IMU (MPU6886)
    M5.IMU.Init();
    
    // Initialize FastLED
    FastLED.addLeds<WS2812, DATA_PIN, GRB>(leds, NUM_LEDS);
    FastLED.setBrightness(BRIGHTNESS_NORMAL);

    // Startup sequence: flash blue 5 times (1 second each)
    for (int i = 0; i < 5; i++) {
        FastLED.setBrightness(BRIGHTNESS_BRAKING);
        fillColor(CRGB(0, 0, 255));  // Blue
        FastLED.show();
        delay(1000);
        FastLED.setBrightness(BRIGHTNESS_NORMAL);
        drawRedAll();
        FastLED.show();
        delay(200);
    }
    
    // Set all LEDs to red
    drawRedAll();
    FastLED.show();
    
    // Initialize smoothing buffer
    for (int i = 0; i < SMOOTHING_SAMPLES; i++) {
        accBuffer[i] = 0;
    }
    
    delay(500);
}

void loop() {
    M5.update();
    
    // Store previous values BEFORE reading new ones
    accX_prev = accX;
    accY_prev = accY;
    accZ_prev = accZ;
    
    // Read accelerometer data
    M5.IMU.getAccelData(&accX, &accY, &accZ);
    
    unsigned long currentTime = millis();
    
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
    // Estimate forward deceleration using Y-axis (forward/back direction when USB faces down)
    // Positive change in forward acceleration indicates deceleration (you feel pushed forward while braking)
    float forwardAccel = accY;
    float forwardChange = forwardAccel - accY_prev;
    float decelChange = forwardChange > 0.0f ? forwardChange : 0.0f;  // Ignore acceleration (negative change)
    
    // Add to smoothing buffer (deceleration only)
    accBuffer[bufferIndex] = decelChange;
    bufferIndex = (bufferIndex + 1) % SMOOTHING_SAMPLES;
    
    // Calculate average for smoothing
    float avgDecelChange = 0;
    for (int i = 0; i < SMOOTHING_SAMPLES; i++) {
        avgDecelChange += accBuffer[i];
    }
    avgDecelChange /= SMOOTHING_SAMPLES;
    
    // Detect braking
    bool brakeDetected = (avgDecelChange > BRAKE_THRESHOLD);
    
    // Update braking state with debouncing and enforce hold
    if (currentTime - lastBrakeChange > BRAKE_DEBOUNCE_MS) {
        if (brakeDetected) {
            if (!isBraking) {
                isBraking = true;
                currentBrightness = BRIGHTNESS_BRAKING;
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
