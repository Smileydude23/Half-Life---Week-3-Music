#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "USB.h"
#include "USBMIDI.h"

#define PIN_SWITCH1   44  
#define PIN_SWITCH2   43 
#define PIN_SWITCH3   6  

#define PIN_SLIDE1    3  
#define PIN_SLIDE2    5  
#define PIN_LED_DATA  4  
#define NUM_LEDS      3   

const int TOUCH_PINS[7] = {9, 10, 11, 12, 13, 2, 1}; 
const int BASE_NOTES[7] = {60, 62, 64, 65, 67, 69, 71}; 

USBMIDI MIDI;
Adafruit_NeoPixel leds(NUM_LEDS, PIN_LED_DATA, NEO_GRB + NEO_KHZ800);
#define TOUCH_THRESHOLD 25000 
bool touchState[7] = {false, false, false, false, false, false, false};
RTC_DATA_ATTR int octaveOffset = 0; 
int lastPitchVal = -1;
int lastVolumeVal = -1;

void handleTouchPads() {
  for (int i = 0; i < 7; i++) {
    uint32_t touchVal = touchRead(TOUCH_PINS[i]);
    bool isTouched = (touchVal > TOUCH_THRESHOLD);
    int currentNote = BASE_NOTES[i] + octaveOffset;
    if (isTouched && !touchState[i]) {
      touchState[i] = true;
      MIDI.noteOn(currentNote, 127, 1);
      leds.setPixelColor(i % NUM_LEDS, leds.Color(0, 180, 255));
      leds.show();
    } 
    else if (!isTouched && touchState[i]) {
      touchState[i] = false;
      MIDI.noteOff(currentNote, 0, 1);
      leds.setPixelColor(i % NUM_LEDS, leds.Color(0, 0, 0));
      leds.show();
    }
  }
}

void handleSlider1() {
  int rawVal = analogRead(PIN_SLIDE1);
  int pitchBendVal = map(rawVal, 0, 4095, 0, 16383);
  if (abs(pitchBendVal - lastPitchVal) > 64) { 
    lastPitchVal = pitchBendVal;   
    MIDI.pitchBend(pitchBendVal, 1); 
  }
}

void handleSlider2() {
  int rawVal = analogRead(PIN_SLIDE2);
  int volumeMidiVal = map(rawVal, 0, 4095, 0, 127);
  
  if (abs(volumeMidiVal - lastVolumeVal) > 1) {
    lastVolumeVal = volumeMidiVal;
    MIDI.controlChange(7, volumeMidiVal, 1);
  }
}

void handleButtons() {
  if (digitalRead(PIN_SWITCH1) == LOW) {
    if (octaveOffset < 36) {
      octaveOffset += 12;
      flashLEDs(leds.Color(0, 150, 0));
    }
    while(digitalRead(PIN_SWITCH1) == LOW);
  }
    if (digitalRead(PIN_SWITCH2) == LOW) {
    if (octaveOffset > -36) {
      octaveOffset -= 12;
      flashLEDs(leds.Color(150, 60, 0));
    }
    while(digitalRead(PIN_SWITCH2) == LOW);
  }
  if (digitalRead(PIN_SWITCH3) == LOW) {
    delay(200);
    for(int i=150; i>=0; i-=10) {
      leds.fill(leds.Color(i, 0, 0)); // Fade red down
      leds.show();
      delay(20);
    }
    leds.clear();
    leds.show();
    esp_sleep_enable_ext0_wakeup(GPIO_NUM_6, 0); 
    esp_deep_sleep_start();
  }
}

void flashLEDs(uint32_t color) {
  leds.fill(color);
  leds.show();
  delay(100);
  leds.clear();
  leds.show();
}

void setup() {
  Serial.begin(115200);
    MIDI.begin();
  USB.begin();
  leds.begin();
  leds.show(); 
  if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0) {
    flashLEDs(leds.Color(0, 0, 150)); 
  }
  pinMode(PIN_SWITCH1, INPUT_PULLUP);
  pinMode(PIN_SWITCH2, INPUT_PULLUP);
  pinMode(PIN_SWITCH3, INPUT_PULLUP);
}

void loop() {
  handleTouchPads();
  handleSlider1();
  handleSlider2();
  handleButtons();  
  delay(10); 
}
