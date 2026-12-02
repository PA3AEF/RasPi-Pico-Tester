// Pico Fixture‑Aware GPIO Pair Diagnostic Tester
// No crosstalk checks — logical testing per pair only
// Onboard LED lights when any error detected
// Copy/paste in Arduino IDE (RP2040 core)

int gpioPins[] = {
  0, 1, 2, 3, 4, 5, 6, 7,
  8, 9, 10, 11, 12, 13, 14, 15,
  16, 17, 18, 19, 20, 21, 22,
  26, 27, 28
};
const int pinCount = sizeof(gpioPins) / sizeof(gpioPins[0]);

// Define your physical loopback pairs here (each pair = {A,B})
int loopPairs[][2] = {
  {0,1}, {2,3}, {4,5}, {6,7},
  {8,9}, {10,11}, {12,13}, {14,15},
  {16,17}, {18,19}, {20,21},
  {22,26}, {27,28}
};
const int pairCount = sizeof(loopPairs) / sizeof(loopPairs[0]);

// Onboard LED pin (Pico onboard LED is on GPIO25)
const int LED_PIN = 25;

// Timing
const int settleMs = 8;    // wait after changing output
const int interPairDelay = 12;

// Summary counters
int cntPairOK = 0;
int cntOpen = 0;
int cntStuckHigh = 0;
int cntStuckLow = 0;

void setup() {
  Serial.begin(115200);
  delay(500);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  Serial.println("\n=== Pico Fixture‑Aware GPIO Pair Diagnostic (no crosstalk) ===");
  Serial.print("Pairs: ");
  Serial.println(pairCount);
  Serial.println("Run started\n");
}

void loop() {
  // reset summary counters
  cntPairOK = cntOpen = cntStuckHigh = cntStuckLow = 0;

  Serial.println("--- NEW TEST RUN ---\n");

  // Test each pair in both directions
  for (int p = 0; p < pairCount; p++) {
    int A = loopPairs[p][0];
    int B = loopPairs[p][1];

    Serial.print("PAIR ");
    Serial.print(A);
    Serial.print(" <-> ");
    Serial.println(B);

    // Test A -> B
    int res1 = testDirectionSafe(A, B);

    delay(interPairDelay);

    // Test B -> A
    int res2 = testDirectionSafe(B, A);

    // Aggregate pair result: if both directions OK -> pair OK
    if (res1 == 0 && res2 == 0) {
      cntPairOK++;
      Serial.println("  PAIR SUMMARY: OK (both directions)");
    } else {
      // count specific conditions (res codes explained below)
      if (res1 == 1 || res2 == 1) cntOpen++;
      if (res1 == 2 || res2 == 2) cntStuckHigh++;
      if (res1 == 3 || res2 == 3) cntStuckLow++;
      Serial.println("  PAIR SUMMARY: ISSUE (see above)");
    }

    Serial.println();
  }

  // Final summary
  Serial.println("=== TEST RUN SUMMARY ===");
  Serial.print(" Total pairs: "); Serial.println(pairCount);
  Serial.print(" Pairs OK:    "); Serial.println(cntPairOK);
  Serial.print(" Open:        "); Serial.println(cntOpen);
  Serial.print(" Stuck HIGH:  "); Serial.println(cntStuckHigh);
  Serial.print(" Stuck LOW:   "); Serial.println(cntStuckLow);
  Serial.println("========================\n");

  // LED: on if any non‑OK condition found
  if (cntPairOK == pairCount) {
    digitalWrite(LED_PIN, LOW); // all good
  } else {
    digitalWrite(LED_PIN, HIGH); // one or more errors
  }

  delay(3000);
}

// Return codes for testDirectionSafe:
// 0 = OK
// 1 = Open / no connection
// 2 = Input stuck HIGH (inHigh==1 && inLow==1)
// 3 = Input stuck LOW  (inHigh==0 && inLow==0)
int testDirectionSafe(int outPin, int inPin) {
  Serial.print("  OUT ");
  Serial.print(outPin);
  Serial.print(" -> IN ");
  Serial.println(inPin);

  // Ensure all other pins are in known safe state before driving
  setAllOthersToInput(outPin, inPin, true);   // prepare for HIGH test

  // Configure output
  pinMode(outPin, OUTPUT);

  // HIGH test
  digitalWrite(outPin, HIGH);
  delay(settleMs);

  // Read expected input with pulldown
  pinMode(inPin, INPUT_PULLDOWN);
  int inHigh = digitalRead(inPin);

  // Prepare for LOW test: set others to pullup
  setAllOthersToInput(outPin, inPin, false);

  // LOW test
  digitalWrite(outPin, LOW);
  delay(settleMs);

  pinMode(inPin, INPUT_PULLUP);
  int inLow = digitalRead(inPin);

  // Return outPin to input to avoid bus conflicts
  pinMode(outPin, INPUT);

  // Report partner results
  Serial.print("    HIGH test: IN=");
  Serial.print(inHigh);
  if (inHigh == 1) Serial.println("  OK");
  else Serial.println("  FAIL (expected 1)");

  Serial.print("    LOW  test: IN=");
  Serial.print(inLow);
  if (inLow == 0) Serial.println("  OK");
  else Serial.println("  FAIL (expected 0)");

  // Diagnose partner status
  int code = 0;
  if (inHigh == 1 && inLow == 0) {
    Serial.println("    DIAG: Pair direction OK");
    code = 0;
  } else if (inHigh == 0 && inLow == 1) {
    Serial.println("    DIAG: No connection between pins (open circuit)");
    code = 1;
  } else if (inHigh == 1 && inLow == 1) {
    Serial.println("    DIAG: Input stuck HIGH or very strong pull-up on IN pin");
    code = 2;
  } else if (inHigh == 0 && inLow == 0) {
    Serial.println("    DIAG: Input stuck LOW or very strong pull-down on IN pin");
    code = 3;
  } else {
    Serial.println("    DIAG: Unknown condition (treat as open)");
    code = 1;
  }

  return code;
}

// Zet alle pins behalve exclude1 en exclude2 in een veilige input toestand
void setAllOthersToInput(int exclude1, int exclude2, bool pullDownForHighTest) {
  for (int i = 0; i < pinCount; i++) {
    int p = gpioPins[i];
    if (p == exclude1 || p == exclude2) continue;
    if (pullDownForHighTest) pinMode(p, INPUT_PULLDOWN);
    else pinMode(p, INPUT_PULLUP);
  }
}
