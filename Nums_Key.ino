// Nums Lock Single Press for Smart Scales


#include <HID-Project.h>

// ==========================================
// CONFIGURATION
// ==========================================

const unsigned long SCALE_BAUD = 9600;
const unsigned long USB_BAUD = 115200;

const byte MAX_FRAME_LENGTH = 32;

// ==========================================
// RAW WEIGHT STORAGE
// ==========================================

char frameBuffer[MAX_FRAME_LENGTH];
byte frameLength = 0;

char latestWeight[MAX_FRAME_LENGTH] = "";
bool validWeightAvailable = false;

char previousLoggedWeight[MAX_FRAME_LENGTH] = "";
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

  // USB HID Keyboard
  BootKeyboard.begin();

  // Weighing scale hardware UART
  Serial1.begin(SCALE_BAUD);

  delay(1000);

  // Read initial Scroll Lock LED state
  previousScrollLockState =
      (BootKeyboard.getLeds() & LED_NUM_LOCK) != 0;

  Serial.println();
  Serial.println("================================");
  Serial.println("WEIGHING SCALE HID SYSTEM");
  Serial.println("================================");

  Serial.println("USB Keyboard: READY");
  Serial.println("Scale UART: 9600 baud");
  Serial.println("Mode: RAW DATA - NO MANIPULATION");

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

    // Store incoming characters exactly as received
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
// STORE RAW WEIGHT FRAME
// ==========================================

void processWeightFrame() {

  // Store the complete received frame without modification

  strcpy(latestWeight, frameBuffer);

  validWeightAvailable = true;

  // Avoid repeatedly printing identical values
  if (!firstWeightReceived ||
      strcmp(latestWeight, previousLoggedWeight) != 0) {

    Serial.print("[RAW DATA RECEIVED]: ");
    Serial.println(latestWeight);

    strcpy(previousLoggedWeight, latestWeight);

    firstWeightReceived = true;
  }
}

// ==========================================
// SINGLE SCROLL LOCK CLICK DETECTION
// ==========================================

void detectScrollLock() {

  bool currentScrollLockState =
      (BootKeyboard.getLeds() & LED_NUM_LOCK) != 0;

  // Detect a single state change
  if (currentScrollLockState != previousScrollLockState) {

    previousScrollLockState = currentScrollLockState;

    Serial.print("[SCROLL LOCK] State changed: ");
    Serial.println(currentScrollLockState ? "ON" : "OFF");

    Serial.println("[SUCCESS] SINGLE CLICK DETECTED");

    sendLatestWeight();
  }
}

// ==========================================
// TYPE RAW WEIGHT
// ==========================================

void sendLatestWeight() {

  if (!validWeightAvailable) {

    Serial.println("[ERROR] No valid weight available");

    return;
  }

  Serial.print("[KEYBOARD] Typing RAW DATA: ");
  Serial.println(latestWeight);

  // Type exactly what was received
  BootKeyboard.print(latestWeight);

  delay(30);

  // Press Enter
  BootKeyboard.write(KEY_RETURN);

  Serial.println("[SUCCESS] Raw data entered!");
  Serial.println("--------------------------------");
}
