// Scroll lock for local cards

#include <HID-Project.h>

// ==========================================
// CONFIGURATION
// ==========================================

const unsigned long SCALE_BAUD = 9600;
const unsigned long USB_BAUD = 115200;

const byte MAX_FRAME_LENGTH = 32;

// ==========================================
// WEIGHT STORAGE
// ==========================================

char frameBuffer[MAX_FRAME_LENGTH];
byte frameLength = 0;

unsigned long latestWeight = 0;
bool validWeightAvailable = false;

unsigned long previousLoggedWeight = 0;
bool firstWeightReceived = false;

// ==========================================
// SCROLL LOCK DETECTION
// ==========================================

bool previousScrollLockState = false;

// ==========================================
// SETUP
// ==========================================

void setup() {

  Serial.begin(USB_BAUD);

  // USB HID keyboard
  BootKeyboard.begin();

  // Weighing scale hardware UART
  Serial1.begin(SCALE_BAUD);

  delay(1000);

  // Read initial Scroll Lock LED state
  previousScrollLockState =
      (BootKeyboard.getLeds() & LED_SCROLL_LOCK) != 0;

  Serial.println();
  Serial.println("================================");
  Serial.println("WEIGHING SCALE HID SYSTEM");
  Serial.println("================================");

  Serial.println("USB Keyboard: READY");
  Serial.println("Scale UART: 2400 baud");

  Serial.print("Initial Scroll Lock: ");
  Serial.println(previousScrollLockState ? "ON" : "OFF");

  Serial.println("Waiting for weight data...");
}

// ==========================================
// MAIN LOOP
// ==========================================

void loop() {

  receiveScaleData();

  detectScrollLock();
}

// ==========================================
// RECEIVE SERIAL DATA
// ==========================================

void receiveScaleData() {

  while (Serial1.available() > 0) {

    char incoming = Serial1.read();

    // Ignore carriage return
    if (incoming == '\r') {
      continue;
    }

    // New line = complete data frame
    if (incoming == '\n') {

      if (frameLength > 0) {

        frameBuffer[frameLength] = '\0';

        processWeightFrame();

        frameLength = 0;
      }

      continue;
    }

    // Store incoming characters
    if (frameLength < MAX_FRAME_LENGTH - 1) {

      frameBuffer[frameLength++] = incoming;

    } else {

      // Invalid/oversized frame
      frameLength = 0;

      Serial.println("[ERROR] Frame buffer overflow");
    }
  }
}

// ==========================================
// PARSE WEIGHT FRAME
// ==========================================

void processWeightFrame() {

  // Expected format: [00015]

  if (frameLength < 3 ||
      frameBuffer[0] != '[' ||
      frameBuffer[frameLength - 1] != ']') {

    Serial.println("[WARNING] Invalid frame");
    return;
  }

  unsigned long parsedWeight = 0;

  // Extract numeric characters
  for (byte i = 1; i < frameLength - 1; i++) {

    char c = frameBuffer[i];

    if (c < '0' || c > '9') {

      Serial.println("[WARNING] Invalid weight digits");
      return;
    }

    parsedWeight =
        parsedWeight * 10UL + (c - '0');
  }

  // Store latest valid weight
  latestWeight = parsedWeight;
  validWeightAvailable = true;

  // Avoid repeatedly printing identical values
  if (!firstWeightReceived ||
      latestWeight != previousLoggedWeight) {

    Serial.print("[WEIGHT RECEIVED] Raw: ");
    Serial.println(latestWeight);

    Serial.print("[WEIGHT RECEIVED] Formatted: ");

    printFormattedSerial(latestWeight);

    previousLoggedWeight = latestWeight;
    firstWeightReceived = true;
  }
}

// ==========================================
// FORMAT WEIGHT
// ==========================================

void printFormattedSerial(unsigned long weight) {

  Serial.print(weight / 100);
  Serial.print(".");

  if ((weight % 100) < 10) {
    Serial.print("0");
  }

  Serial.println(weight % 100);
}

// ==========================================
// SINGLE SCROLL LOCK CLICK DETECTION
// ==========================================

void detectScrollLock() {

  bool currentScrollLockState =
      (BootKeyboard.getLeds() & LED_SCROLL_LOCK) != 0;

  // Detect a single state change (ON or OFF)
  if (currentScrollLockState != previousScrollLockState) {

    previousScrollLockState = currentScrollLockState;

    Serial.print("[SCROLL LOCK] State changed: ");
    Serial.println(currentScrollLockState ? "ON" : "OFF");

    Serial.println("[SUCCESS] SINGLE CLICK DETECTED");

    sendLatestWeight();
  }
}

// ==========================================
// TYPE LATEST WEIGHT
// ==========================================

void sendLatestWeight() {

  if (!validWeightAvailable) {
    Serial.println("[ERROR] No valid weight available");
    return;
  }

  char output[20];

  snprintf(
    output,
    sizeof(output),
    "%lu.%02lu",
    latestWeight / 100,
    latestWeight % 100
  );

  Serial.print("[KEYBOARD] Typing: ");
  Serial.println(output);

  BootKeyboard.print(output);

  delay(30);

  BootKeyboard.write(KEY_RETURN);

  Serial.println("[SUCCESS] Weight entered!");
  Serial.println("--------------------------------");
}