#include <HijelHID_BLEKeyboard.h>
#include <BLEHIDMediaKeys.h>
#include "esp_pm.h"
#include "esp_sleep.h"
#include <WiFi.h>
#include "driver/periph_ctrl.h"
HijelHID_BLEKeyboard keyboard("Joes Waterproof Remote", "Joevial Devices", 100);

#define btnRight 4
#define btnCenter 0
#define btnLeft 1
#define btnDown 5
#define btnUp 3
#define vBatpin 2
#define BUTTON_PIN_BITMASK(GPIO) (1ULL << GPIO)
double mapf(float x, float in_min, float in_max, float out_min, float out_max);
void gotosleep();
bool playing = false;
unsigned long previousBlink = 0;
int batPct = 100;
float vBat;
bool connected = false;
unsigned long lastConnectionTime = 0;
const unsigned long CONNECTION_TIMEOUT = 30000; // 30 seconds in milliseconds

void gotosleep() {
  pinMode(btnRight, INPUT_PULLDOWN);
  pinMode(btnCenter, INPUT_PULLDOWN);
  pinMode(btnLeft, INPUT_PULLDOWN);
  pinMode(btnDown, INPUT_PULLDOWN);
  pinMode(btnUp, INPUT_PULLDOWN);


      uint64_t bitmask = BUTTON_PIN_BITMASK(GPIO_NUM_0) | BUTTON_PIN_BITMASK(GPIO_NUM_1) | BUTTON_PIN_BITMASK(GPIO_NUM_3) | BUTTON_PIN_BITMASK(GPIO_NUM_4) | BUTTON_PIN_BITMASK(GPIO_NUM_5);

      esp_deep_sleep_enable_gpio_wakeup(bitmask, ESP_GPIO_WAKEUP_GPIO_HIGH);
      delay(1);
      esp_deep_sleep_start();
      //esp_light_sleep_start();
      delay(1000);
}

void readBattery() {
  vBat = analogReadMilliVolts(vBatpin) / 500.0;
  //vBat = analogReadMilliVolts(vBatpin) / 500.0;
  batPct = constrain(mapf(vBat, 3.2, 4.2, 0, 100), 1, 100);
  ///batPct = 100;
  keyboard.setBatteryLevel(batPct);
  //Serial.printf("vBat: %.2f  batPct: %d%%\n", vBat, batPct);
}

void setup() {
  WiFi.disconnect();
  WiFi.mode(WIFI_OFF);
  //Serial.begin(115200);
  //Serial.println("Starting BLE work!");
  //keyboard.setDebugLevel(HIDLogLevel::Verbose);
  keyboard.begin();

  pinMode(vBatpin, INPUT);
  pinMode(btnRight, INPUT_PULLDOWN);
  pinMode(btnCenter, INPUT_PULLDOWN);
  pinMode(btnLeft, INPUT_PULLDOWN);
  pinMode(btnDown, INPUT_PULLDOWN);
  pinMode(btnUp, INPUT_PULLDOWN);
  pinMode(8, OUTPUT);
  digitalWrite(8, HIGH);


  readBattery();
  lastConnectionTime = millis();
  //Serial.println("Starting loop!");
}

double mapf(float x, float in_min, float in_max, float out_min, float out_max) {
  return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

void loop() {
  if (keyboard.isConnected()) {
    lastConnectionTime = millis();
    // Heartbeat blink + battery update, interval scales with battery %
    unsigned long blinkInterval = (batPct * 100);
    if (millis() - previousBlink >= blinkInterval) {
      //Serial.println("blinkinterval: " + String(blinkInterval) + "ms");
      readBattery();
      digitalWrite(8, LOW);
      delay(10);
      digitalWrite(8, HIGH);
      previousBlink = millis();
    }

    // btnRight — Next Track (tap) / Fast Forward (long press hold)
    if (digitalRead(btnRight) == HIGH) {
      digitalWrite(8, LOW);
      unsigned long pressTime = millis();
      bool longPress = false;
      while (digitalRead(btnRight) == HIGH) {
        if (!longPress && millis() - pressTime > 1000) {
          longPress = true;
          //Serial.println("Fast Forward");
        }
        if (longPress) {
          keyboard.press(KEY_RIGHT);
          delay(120);
          keyboard.release(KEY_RIGHT);
        } else {
          delay(1);
        }
      }
      if (!longPress) {
        //Serial.println("Next Track");
        keyboard.tap(MEDIA_NEXT_TRACK);
      }
      digitalWrite(8, HIGH);
    }

    // btnLeft — Previous Track (tap) / Rewind (long press hold)
    if (digitalRead(btnLeft) == HIGH) {
      digitalWrite(8, LOW);
      unsigned long pressTime = millis();
      bool longPress = false;
      while (digitalRead(btnLeft) == HIGH) {
        if (!longPress && millis() - pressTime > 1000) {
          longPress = true;
          //Serial.println("Rewind");
        }
        if (longPress) {
          keyboard.press(KEY_LEFT);
          delay(120);
          keyboard.release(KEY_LEFT);
        } else {
          delay(1);
        }
      }
      if (!longPress) {
        //Serial.println("Previous Track");
        keyboard.tap(MEDIA_PREV_TRACK);
      }
      digitalWrite(8, HIGH);
    }

    // btnCenter — Play / Stop toggle (tap) / Go to sleep (long press > 5 seconds)
    if (digitalRead(btnCenter) == HIGH) {
      digitalWrite(8, LOW);
      unsigned long pressTime = millis();
      bool longPress = false;
      while (digitalRead(btnCenter) == HIGH) {
        if (!longPress && millis() - pressTime > 5000) {
          longPress = true;
        }
        delay(1);
      }
      if (longPress) {
        //Serial.println("Going to sleep");
        gotosleep();
      } else {
        if (playing) {
          //Serial.println("Stop");
          keyboard.tap(MEDIA_STOP);
          playing = false;
        } else {
          //Serial.println("Play");
          keyboard.tap(MEDIA_PLAY);
          playing = true;
        }
      }
      digitalWrite(8, HIGH);
    }

    // btnUp — Volume Up: tap on short press, press/release repeat on long hold
    if (digitalRead(btnUp) == HIGH) {
      digitalWrite(8, LOW);
      unsigned long pressTime = millis();
      bool longPress = false;
      //Serial.println("Volume Up");
      keyboard.tap(MEDIA_VOLUME_UP);
      while (digitalRead(btnUp) == HIGH) {
        if (!longPress && millis() - pressTime > 1000) {
          longPress = true;
        }
        if (longPress) { //REMOVE LONGPRESS VOLUME UP TO PREVENT ACCIDENTAL LONG HOLD VOLUME MAXING
          //keyboard.press(MEDIA_VOLUME_UP);
          //delay(120);
         //keyboard.release(MEDIA_VOLUME_UP);
        } else {
          delay(1);
        }
      }
      digitalWrite(8, HIGH);
    }

    // btnDown — Volume Down: tap on short press, press/release repeat on long hold
    if (digitalRead(btnDown) == HIGH) {
      digitalWrite(8, LOW);
      unsigned long pressTime = millis();
      bool longPress = false;
      //Serial.println("Volume Down");
      keyboard.tap(MEDIA_VOLUME_DOWN);
      while (digitalRead(btnDown) == HIGH) {
        if (!longPress && millis() - pressTime > 1000) {
          longPress = true;
        }
        if (longPress) {
          keyboard.press(MEDIA_VOLUME_DOWN);
          delay(120);
          keyboard.release(MEDIA_VOLUME_DOWN);
        } else {
          delay(1);
        }
      }
      digitalWrite(8, HIGH);
    }
  if (!connected){
      keyboard.tap(MEDIA_VOLUME_UP);
      delay(100);
  }
  connected = true;
  } else {
    // Not connected — fast blink
    if (millis() - previousBlink >= 250) {
      digitalWrite(8, LOW);
      delay(10);
      digitalWrite(8, HIGH);
      previousBlink = millis();
    
      // Check if disconnected for 30 seconds — enter deep sleep
      if (millis() - lastConnectionTime >= CONNECTION_TIMEOUT) {
        //Serial.println("No connection for 30 seconds, going to sleep...");
        gotosleep();
      }
    }
  }

  delay(10);
}