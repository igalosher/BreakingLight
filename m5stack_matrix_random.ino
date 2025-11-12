#include <M5Atom.h>
#include <FastLED.h>

#define NUM_LEDS 25        // ATOM Matrix has 5x5 = 25 LEDs
#define DATA_PIN 27        // Data pin for WS2812 LEDs on ATOM Matrix
#define BRIGHTNESS 50      // Brightness level (0-255), lower to prevent overheating

CRGB leds[NUM_LEDS];

void setup() {
    // Initialize M5Atom
    M5.begin(true, false, true);
    
    // Initialize FastLED
    FastLED.addLeds<WS2812, DATA_PIN, GRB>(leds, NUM_LEDS);
    FastLED.setBrightness(BRIGHTNESS);
    FastLED.clear();
    FastLED.show();
    
    // Initialize random seed
    randomSeed(analogRead(0));
    
    delay(500);
}

void loop() {
    // Generate random RGB color values
    uint8_t r = random(0, 256);
    uint8_t g = random(0, 256);
    uint8_t b = random(0, 256);
    
    // Set all LEDs to the same random color
    for (int i = 0; i < NUM_LEDS; i++) {
        leds[i] = CRGB(r, g, b);
    }
    
    // Update the LED display
    FastLED.show();
    
    // Wait for 1 second (1000 milliseconds)
    delay(1000);
}

