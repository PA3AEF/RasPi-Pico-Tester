// Stepwise Pin Scope Tester for Pico (Arduino core)
// Press ENTER to set the current pin HIGH, press ENTER again to set it LOW and advance.
// Type 'a' + ENTER to auto-run remaining pins.
// Copy/paste into Arduino IDE (RP2040 core)

int gpioPins[] = {
  0, 1, 2, 3, 4, 5, 6, 7,
  8, 9, 10, 11, 12, 13, 14, 15,
  16, 17, 18, 19, 20, 21, 22,
  26, 27, 28
};
const int pinCount = sizeof(gpioPins) / sizeof(gpioPins[0]);

const int LED_PIN = 25; // onboard LED
bool autoMode = false;

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  // brief wait for host serial
  unsigned long start = millis();
  while (!Serial && millis() - start < 1500) { delay(10); }

  Serial.println();
  Serial.println("=== Stepwise Pin Scope Tester ===");
  Serial.println("Press ENTER to set pin HIGH, press ENTER again to set it LOW and advance.");
  Serial.println("Type 'a' + ENTER to auto-run remaining pins.");
  Serial.println();
}

void loop() {
  autoMode = false;

  for (int i = 0; i < pinCount; ++i) {
    int p = gpioPins[i];

    Serial.print("Next: Pin ");
    Serial.print(p);
    Serial.println(" (press ENTER to set HIGH)");

    // wait for user to press Enter or enable auto
    waitForEnterOrAuto();

    // If autoMode engaged, skip prompts and run automatically
    if (!autoMode) Serial.print("Setting Pin "), Serial.print(p), Serial.println(" HIGH");

    // Make sure all other pins are inputs to avoid conflicts
    safeAllPinsInputExcept(p);

    // Drive pin HIGH and hold so you can scope it
    pinMode(p, OUTPUT);
    digitalWrite(p, HIGH);
    digitalWrite(LED_PIN, HIGH); // visual indicator while pin driven

    // Wait for Enter to set LOW (or auto)
    if (!autoMode) {
      Serial.println("Pin is HIGH. Press ENTER to set LOW and advance.");
      waitForEnterOrAuto();
    } else {
      // small hold when auto
      delay(400);
    }

    // Set pin LOW and release to INPUT
    digitalWrite(p, LOW);
    pinMode(p, INPUT);
    digitalWrite(LED_PIN, LOW);

    if (!autoMode) Serial.print("Pin "), Serial.print(p), Serial.println(" set LOW. Advancing.");
    else delay(120); // small gap in auto mode
  }

  Serial.println();
  Serial.println("All pins processed. Run complete.");
  Serial.println("Press ENTER to start again, or type 'a' + ENTER to auto-run next time.");
  waitForEnterOrAuto();
}

// Wait for Enter; if user types 'a' then enable autoMode
void waitForEnterOrAuto() {
  if (autoMode) return;

  while (true) {
    if (Serial.available()) {
      String s = Serial.readStringUntil('\n');
      s.trim();
      if (s.length() == 0) {
        // plain Enter
        return;
      }
      if (s.equalsIgnoreCase("a")) {
        autoMode = true;
        Serial.println("Auto-run enabled.");
        return;
      }
      // ignore other input and keep waiting
      Serial.println("Unrecognized input. Press ENTER or type 'a' + ENTER.");
    }
    delay(10);
  }
}

// Set all known pins to INPUT to avoid accidental drivers
void safeAllPinsInputExcept(int excludePin) {
  for (int i = 0; i < pinCount; i++) {
    int p = gpioPins[i];
    if (p == excludePin) continue;
    pinMode(p, INPUT);
  }
}

