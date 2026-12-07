#include <Wire.h>
#include "MAX30105.h"
#include "heartRate.h"

// ==========================================
// AUTISM ASSISTANCE DEVICE
// ESP32 DEVKIT V1
// ==========================================

// PIN CONFIGURATION

#define SOUND_PIN   34
#define LDR_PIN     35
#define GSR_PIN     32

#define SOS_BUTTON  25
#define LED_PIN     27
#define BUZZER_PIN  26

// ==========================================
// SENSOR THRESHOLDS
// INITIAL PROTOTYPE VALUES - CALIBRATE
// ==========================================

// Heart rate warning limits
const float LOW_HR_LIMIT = 50.0;
const float HIGH_HR_LIMIT = 120.0;

// Sound variation threshold
const int SOUND_THRESHOLD = 250;

// GSR difference from personal baseline
const int GSR_THRESHOLD = 150;

// LDR logic
// Change to false if your LDR works in reverse
const bool DARK_IS_LOW = true;

// Automatic alert must persist this long
const unsigned long ALERT_CONFIRM_TIME = 5000;

// ==========================================
// MAX30102
// ==========================================

MAX30105 particleSensor;

bool max30102Available = false;
bool fingerDetected = false;
bool heartWarning = false;

const byte RATE_SIZE = 4;
byte rates[RATE_SIZE];

byte rateSpot = 0;
byte beatCount = 0;

float bpm = 0;
float averageBPM = 0;

unsigned long lastBeat = 0;
unsigned long lastFingerTime = 0;

const unsigned long FINGER_TIMEOUT = 3000;

// ==========================================
// SOUND SENSOR
// ==========================================

int soundPeak = 0;
int soundMinimum = 4095;
int soundLevel = 0;

bool soundWarning = false;

unsigned long lastSoundSample = 0;
unsigned long lastSoundPrint = 0;

const unsigned long SOUND_SAMPLE_INTERVAL = 5;
const unsigned long SOUND_PRINT_INTERVAL = 1000;

// ==========================================
// LDR SENSOR
// ==========================================

int ldrValue = 0;
bool darkWarning = false;

unsigned long lastLDRTime = 0;

// ==========================================
// GSR SENSOR
// ==========================================

int gsrValue = 0;
int gsrBaseline = 0;

long gsrTotal = 0;
int gsrSamples = 0;

bool gsrCalibrated = false;
bool gsrWarning = false;

unsigned long calibrationStart = 0;
unsigned long lastGSRSample = 0;
unsigned long lastGSRPrint = 0;

const unsigned long GSR_SAMPLE_INTERVAL = 100;
const unsigned long GSR_PRINT_INTERVAL = 1000;

// ==========================================
// SOS BUTTON
// ==========================================

bool sosActive = false;

bool lastButtonReading = HIGH;
bool stableButtonState = HIGH;

unsigned long lastDebounceTime = 0;

const unsigned long DEBOUNCE_DELAY = 50;

// ==========================================
// AUTOMATIC ALERT
// ==========================================

bool automaticAlert = false;
bool alertCondition = false;

unsigned long alertStartTime = 0;

bool buzzerState = false;
unsigned long lastBuzzerTime = 0;

const unsigned long BUZZER_ON_TIME = 300;
const unsigned long BUZZER_OFF_TIME = 700;

// ==========================================
// GENERAL TIMERS
// ==========================================

unsigned long lastStatusTime = 0;
unsigned long lastHeartPrint = 0;
unsigned long lastLDRPrint = 0;

// ==========================================
// SETUP
// ==========================================

void setup() {

  Serial.begin(115200);

  pinMode(SOUND_PIN, INPUT);
  pinMode(LDR_PIN, INPUT);
  pinMode(GSR_PIN, INPUT);

  pinMode(SOS_BUTTON, INPUT_PULLUP);

  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  analogReadResolution(12);

  Wire.begin(21, 22);

  Serial.println();
  Serial.println("==================================");
  Serial.println(" AUTISM ASSISTANCE DEVICE");
  Serial.println(" AUTOMATIC SENSOR MONITORING");
  Serial.println("==================================");

  // Initialize MAX30102

  if (particleSensor.begin(Wire, I2C_SPEED_FAST)) {

    max30102Available = true;

    Serial.println("MAX30102: CONNECTED");

    particleSensor.setup(
      60,
      4,
      2,
      100,
      411,
      4096
    );

    particleSensor.setPulseAmplitudeRed(0x1F);
    particleSensor.setPulseAmplitudeIR(0x1F);

  } else {

    max30102Available = false;

    Serial.println("MAX30102: NOT FOUND");
  }

  calibrationStart = millis();

  Serial.println("GSR CALIBRATION STARTED");
  Serial.println("Keep electrode conditions steady.");
}

// ==========================================
// MAX30102 HEART RATE
// ==========================================

void readHeartRate() {

  if (!max30102Available) {
    return;
  }

  long irValue = particleSensor.getIR();

  if (irValue > 50000) {

    fingerDetected = true;
    lastFingerTime = millis();

    if (checkForBeat(irValue)) {

      unsigned long currentTime = millis();

      if (lastBeat != 0) {

        float currentBPM =
          60000.0 / (currentTime - lastBeat);

        if (currentBPM > 40 && currentBPM < 180) {

          rates[rateSpot] = (byte)currentBPM;

          rateSpot = (rateSpot + 1) % RATE_SIZE;

          if (beatCount < RATE_SIZE) {
            beatCount++;
          }

          int total = 0;

          for (byte i = 0; i < beatCount; i++) {
            total += rates[i];
          }

          averageBPM = (float)total / beatCount;
          bpm = currentBPM;

          Serial.print("[HEART RATE] ");
          Serial.print(averageBPM);
          Serial.println(" BPM");
        }
      }

      lastBeat = currentTime;
    }

    if (beatCount >= RATE_SIZE) {

      heartWarning =
        (averageBPM < LOW_HR_LIMIT ||
         averageBPM > HIGH_HR_LIMIT);

    } else {

      heartWarning = false;
    }

  } else {

    fingerDetected = false;
    heartWarning = false;

    beatCount = 0;
    rateSpot = 0;

    averageBPM = 0;
    lastBeat = 0;
  }

  // Remove stale readings if finger is removed
  if (millis() - lastFingerTime > FINGER_TIMEOUT) {

    fingerDetected = false;
    heartWarning = false;

    beatCount = 0;
    rateSpot = 0;

    averageBPM = 0;
    lastBeat = 0;
  }
}

// ==========================================
// MAX4466 SOUND SENSOR
// ==========================================

void readSound() {

  unsigned long now = millis();

  if (now - lastSoundSample >= SOUND_SAMPLE_INTERVAL) {

    lastSoundSample = now;

    int reading = analogRead(SOUND_PIN);

    if (reading > soundPeak) {
      soundPeak = reading;
    }

    if (reading < soundMinimum) {
      soundMinimum = reading;
    }
  }

  if (now - lastSoundPrint >= SOUND_PRINT_INTERVAL) {

    lastSoundPrint = now;

    soundLevel = soundPeak - soundMinimum;

    soundWarning = soundLevel > SOUND_THRESHOLD;

    Serial.print("[SOUND VARIATION] ");
    Serial.println(soundLevel);

    if (soundWarning) {
      Serial.println("SOUND WARNING DETECTED");
    }

    soundPeak = 0;
    soundMinimum = 4095;
  }
}

// ==========================================
// LDR SENSOR
// ==========================================

void readLDR() {

  ldrValue = digitalRead(LDR_PIN);

  if (DARK_IS_LOW) {
    darkWarning = (ldrValue == LOW);
  } else {
    darkWarning = (ldrValue == HIGH);
  }

  Serial.print("[LDR] ");
  Serial.print(ldrValue);

  Serial.print(" | ");

  Serial.println(darkWarning ? "DARK" : "BRIGHT");

  lastLDRPrint = millis();
}

// ==========================================
// GSR SENSOR
// ==========================================

void readGSR() {

  unsigned long now = millis();

  if (now - lastGSRSample < GSR_SAMPLE_INTERVAL) {
    return;
  }

  lastGSRSample = now;

  gsrValue = analogRead(GSR_PIN);

  // Collect baseline during first 5 seconds

  if (!gsrCalibrated) {

    gsrTotal += gsrValue;
    gsrSamples++;

    if (now - calibrationStart >= 5000) {

      if (gsrSamples > 0) {

        gsrBaseline = gsrTotal / gsrSamples;

        gsrCalibrated = true;

        Serial.print("[GSR BASELINE] ");
        Serial.println(gsrBaseline);
      }
    }
  }

  // Compare readings against baseline

  if (gsrCalibrated) {

    int difference = abs(gsrValue - gsrBaseline);

    gsrWarning = difference > GSR_THRESHOLD;
  }

  // Print every 1 second

  if (now - lastGSRPrint >= GSR_PRINT_INTERVAL) {

    lastGSRPrint = now;

    Serial.print("[GSR READING] ");
    Serial.println(gsrValue);

    if (gsrCalibrated) {

      Serial.print("[GSR BASELINE] ");
      Serial.println(gsrBaseline);

      Serial.print("[GSR DIFFERENCE] ");
      Serial.println(abs(gsrValue - gsrBaseline));

      Serial.println(
        gsrWarning ? "GSR CHANGE DETECTED" : "GSR NORMAL"
      );

    } else {

      Serial.println("GSR CALIBRATING...");
    }
  }
}

// ==========================================
// LDR PRINT INTERVAL
// ==========================================

void updateLDR() {

  if (millis() - lastLDRTime >= 1500) {

    lastLDRTime = millis();

    readLDR();
  }
}

// ==========================================
// SOS BUTTON
// ==========================================

void readSOSButton() {

  bool reading = digitalRead(SOS_BUTTON);

  if (reading != lastButtonReading) {
    lastDebounceTime = millis();
  }

  if (millis() - lastDebounceTime > DEBOUNCE_DELAY) {

    if (reading != stableButtonState) {

      stableButtonState = reading;

      if (stableButtonState == LOW) {

        sosActive = !sosActive;

        if (sosActive) {
          Serial.println("!!! MANUAL SOS ACTIVATED !!!");
        } else {
          Serial.println("MANUAL SOS DEACTIVATED");
        }
      }
    }
  }

  lastButtonReading = reading;
}

// ==========================================
// AUTOMATIC ALERT CONDITIONS
// ==========================================

void checkAutomaticAlert() {

  // Require GSR and heart-rate warnings,
  // plus at least one environmental warning.

  alertCondition =
    gsrWarning &&
    heartWarning &&
    (soundWarning || darkWarning);

  if (alertCondition) {

    if (alertStartTime == 0) {

      alertStartTime = millis();

      Serial.println("Possible unusual sensor combination detected.");
      Serial.println("Checking whether it continues...");
    }

    if (millis() - alertStartTime >= ALERT_CONFIRM_TIME) {

      if (!automaticAlert) {

        automaticAlert = true;

        Serial.println();
        Serial.println("!!!!!!!! AUTOMATIC ALERT !!!!!!!!");
        Serial.println("Sustained sensor combination detected.");
      }
    }

  } else {

    alertStartTime = 0;

    if (automaticAlert) {
      Serial.println("Automatic alert condition cleared.");
    }

    automaticAlert = false;
  }
}

// ==========================================
// LED AND BUZZER CONTROL
// ==========================================

void controlAlerts() {

  bool warning =
    sosActive ||
    automaticAlert ||
    heartWarning ||
    soundWarning ||
    darkWarning ||
    gsrWarning;

  digitalWrite(LED_PIN, warning ? HIGH : LOW);

  // SOS or automatic alert activates buzzer

  if (sosActive || automaticAlert) {

    unsigned long now = millis();

    unsigned long interval =
      buzzerState ? BUZZER_ON_TIME : BUZZER_OFF_TIME;

    if (now - lastBuzzerTime >= interval) {

      lastBuzzerTime = now;

      buzzerState = !buzzerState;

      digitalWrite(
        BUZZER_PIN,
        buzzerState ? HIGH : LOW
      );
    }

  } else {

    buzzerState = false;

    digitalWrite(BUZZER_PIN, LOW);
  }
}

// ==========================================
// SYSTEM STATUS
// ==========================================

void printStatus() {

  Serial.println();
  Serial.println("========== SYSTEM STATUS ==========");

  Serial.print("Finger detected: ");
  Serial.println(fingerDetected ? "YES" : "NO");

  Serial.print("Heart warning: ");
  Serial.println(heartWarning ? "HIGH" : "LOW");

  Serial.print("Sound warning: ");
  Serial.println(soundWarning ? "HIGH" : "LOW");

  Serial.print("Dark warning: ");
  Serial.println(darkWarning ? "HIGH" : "LOW");

  Serial.print("GSR warning: ");
  Serial.println(gsrWarning ? "HIGH" : "LOW");

  Serial.print("Automatic alert: ");
  Serial.println(automaticAlert ? "ACTIVE" : "INACTIVE");

  Serial.print("Manual SOS: ");
  Serial.println(sosActive ? "ACTIVE" : "INACTIVE");

  Serial.println("===================================");

}

// ==========================================
// MAIN LOOP
// ==========================================

void loop() {

  // Read sensors
  readHeartRate();

  readSound();

  readGSR();

  updateLDR();

  // Check manual SOS
  readSOSButton();

  // Check automatic alert combination
  checkAutomaticAlert();

  // Operate LED and buzzer
  controlAlerts();

  // Print status every 3 seconds
  if (millis() - lastStatusTime >= 3000) {

    lastStatusTime = millis();

    printStatus();
  }
}