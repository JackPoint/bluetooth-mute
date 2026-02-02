#include <Arduino.h>
#include <BleKeyboard.h>

#define BUTTON_PIN 2
#define LED_PIN 8 // Built-in LED on LOLIN C3 Mini

// Timings
#define LONG_PRESS_MS 1500
#define DEBOUNCE_MS 30
#define LED_FLASH_MS 200 // LED flash duration

BleKeyboard bleKeyboard("Jack's Mute Btn");

bool buttonState = HIGH;
bool lastButtonState = HIGH;
unsigned long pressStartTime = 0;
bool longPressHandled = false;

void setup()
{
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH); // LED off on startup (active-low)
  bleKeyboard.begin();
}

void loop()
{
  bool reading = digitalRead(BUTTON_PIN);

  // Simple debouncing
  static unsigned long lastDebounceTime = 0;
  if (reading != lastButtonState)
  {
    lastDebounceTime = millis();
  }

  if ((millis() - lastDebounceTime) > DEBOUNCE_MS)
  {
    if (reading != buttonState)
    {
      buttonState = reading;

      // Button pressed
      if (buttonState == LOW)
      {
        pressStartTime = millis();
        longPressHandled = false;
      }

      // Button released
      if (buttonState == HIGH)
      {
        unsigned long pressDuration = millis() - pressStartTime;

        if (pressDuration < LONG_PRESS_MS && bleKeyboard.isConnected())
        {
          // Flash LED to indicate action
          digitalWrite(LED_PIN, LOW); // Turn LED on (active-low)

          // SHORT PRESS → MUTE (Alt+Win+K)
          bleKeyboard.press(KEY_LEFT_ALT);
          bleKeyboard.press(KEY_LEFT_GUI);
          bleKeyboard.press('k');
          delay(50);
          bleKeyboard.releaseAll();

          // Turn off LED after flash duration
          delay(LED_FLASH_MS);
          digitalWrite(LED_PIN, HIGH); // Turn LED off (active-low)
        }
      }
    }
  }

  // LONG PRESS → BLE pairing reset
  if (buttonState == LOW && !longPressHandled)
  {
    if (millis() - pressStartTime >= LONG_PRESS_MS)
    {
      longPressHandled = true;

      bleKeyboard.end(); // Stop BLE
      delay(300);
      bleKeyboard.begin(); // Start again → pairing mode
    }
  }

  lastButtonState = reading;
}
