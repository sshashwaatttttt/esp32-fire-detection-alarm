// Option B Hardware Connections:
// - MQ-135: VCC -> VIN (5V), GND -> ESP32 GND #1, A0 -> GPIO 34
// - Buzzer Driver: GPIO 25 -> 1 kOhm resistor -> NPN Transistor Base (B)
// - Transistor Emitter (E) -> ESP32 GND #2 (common ground)
// - HYT-1203C Buzzer: (+) -> 3.3V or VIN (5V), (-) -> NPN Transistor Collector (C)
// - Optional visual status: Built-in ESP32 LED on GPIO 2 (no external LEDs/resistors)

const int mq135Pin = 34;     // MQ-135 analog output pin
const int buzzerPin = 25;    // Option B: GPIO 25 -> 1 kOhm resistor -> NPN transistor Base
const int onboardLed = 2;    // Built-in ESP32 LED (optional status indicator)

const int marginAboveBaseline = 350;  // Alarm triggers when reading exceeds (baseline + margin)
const int sampleCount = 10;           // Samples averaged per check to smooth ADC readings
const int requiredHighChecks = 3;     // Consecutive high readings needed to trigger alarm
const unsigned long clearDelayMs = 2000; // Wait 2 seconds after smoke clears before returning to normal

int baseline = 0;
int highCounter = 0;
bool alarmActive = false;
bool waitingToClear = false;
unsigned long smokeClearedAt = 0;

int readSmoothedSensor() {
  long total = 0;
  for (int i = 0; i < sampleCount; i++) {
    total += analogRead(mq135Pin);
    delay(10);
  }
  return total / sampleCount;
}

void calibrateBaseline() {
  Serial.println("Calibrating clean-air baseline...");
  long sum = 0;
  const int calSteps = 30;

  for (int i = 0; i < calSteps; i++) {
    int val = readSmoothedSensor();
    sum += val;

    digitalWrite(onboardLed, (i % 2 == 0) ? HIGH : LOW);
    Serial.print("Calibrating ");
    Serial.print(i + 1);
    Serial.print("/");
    Serial.print(calSteps);
    Serial.print(" | Reading: ");
    Serial.println(val);
    delay(900);
  }

  baseline = sum / calSteps;
  digitalWrite(onboardLed, LOW);

  Serial.print("Baseline: ");
  Serial.print(baseline);
  Serial.print(" | Alarm Threshold: ");
  Serial.println(baseline + marginAboveBaseline);
}

void setup() {
  Serial.begin(115200);
  pinMode(buzzerPin, OUTPUT);
  pinMode(onboardLed, OUTPUT);

  // Keep GPIO 25 LOW at startup so the NPN transistor stays OFF and buzzer stays silent
  digitalWrite(buzzerPin, LOW);
  digitalWrite(onboardLed, LOW);

  calibrateBaseline();
}

void loop() {
  int currentVal = readSmoothedSensor();
  int threshold = baseline + marginAboveBaseline;

  if (currentVal > threshold) {
    highCounter++;
    waitingToClear = false;
    if (highCounter >= requiredHighChecks) {
      alarmActive = true;
    }
  } else {
    highCounter = 0;
    if (alarmActive) {
      if (!waitingToClear) {
        waitingToClear = true;
        smokeClearedAt = millis();
      } else if (millis() - smokeClearedAt >= clearDelayMs) {
        alarmActive = false;
        waitingToClear = false;
      }
    } else {
      waitingToClear = false;
    }
  }

  Serial.print("Baseline: ");
  Serial.print(baseline);
  Serial.print(" | Smoothed: ");
  Serial.print(currentVal);
  Serial.print(" | Threshold: ");
  Serial.print(threshold);
  Serial.print(" | State: ");
  if (alarmActive && waitingToClear) {
    Serial.println("ALARM (CLEARING 2s)");
  } else {
    Serial.println(alarmActive ? "ALARM" : "NORMAL");
  }

  if (alarmActive) {
    // Drive GPIO 25 HIGH through 1 kOhm resistor to turn ON NPN transistor & HYT-1203C buzzer
    digitalWrite(buzzerPin, HIGH);
    digitalWrite(onboardLed, HIGH);
    delay(150);

    // Drive GPIO 25 LOW to turn OFF NPN transistor & pause buzzer pulse
    digitalWrite(buzzerPin, LOW);
    digitalWrite(onboardLed, LOW);
    delay(150);
  } else {
    digitalWrite(buzzerPin, LOW);
    digitalWrite(onboardLed, LOW);
    delay(300);
  }
}
