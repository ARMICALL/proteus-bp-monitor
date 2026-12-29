#include <LiquidCrystal.h>

// Payehaye LCD: RS, E, D4, D5, D6, D7
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

const int sensorPin = A0;
const int ledGreen  = 8;
const int ledRed    = 9;
const int ledYellow = 10;

enum BpState {
  STATE_LOW,
  STATE_NORMAL,
  STATE_HIGH,
  STATE_CRISIS,
  STATE_FAULT
};

BpState currentState = STATE_NORMAL;

float emaSys = -1.0f;
int minSys = 999;
int maxSys = 0;
bool hasValidReading = false;

uint8_t viewMode = 0; // 0: Status, 1: MAP & kPa, 2: Min/Max
unsigned long lastSampleMs = 0;
unsigned long lastLcdMs    = 0;
unsigned long lastViewMs   = 0;
unsigned long lastBlinkMs  = 0;
bool blinkState = false;

// Custom icon: heart
byte heartChar[8] = {
  0b00000,
  0b01010,
  0b11111,
  0b11111,
  0b01110,
  0b00100,
  0b00000,
  0b00000
};

void setup() {
  lcd.begin(16, 2);
  lcd.createChar(0, heartChar);

  pinMode(ledGreen, OUTPUT);
  pinMode(ledRed, OUTPUT);
  pinMode(ledYellow, OUTPUT);

  Serial.begin(9600);
  Serial.println("ts_ms,adc,kpa,sys,dia,map,min_sys,max_sys,state");

  lcd.setCursor(0, 0);
  lcd.print("BP Monitor SW+");
  lcd.setCursor(0, 1);
  lcd.print("Ready...");
  delay(1000);
  lcd.clear();
}

int readMedianAdc() {
  const int N = 7;
  int buf[N];
  for (int i = 0; i < N; i++) {
    buf[i] = analogRead(sensorPin);
  }
  for (int i = 1; i < N; i++) {
    int key = buf[i];
    int j = i - 1;
    while (j >= 0 && buf[j] > key) {
      buf[j + 1] = buf[j];
      j--;
    }
    buf[j + 1] = key;
  }
  return buf[N / 2];
}

BpState classifyWithHysteresis(float sys, BpState prev) {
  switch (prev) {
    case STATE_LOW:
      if (sys >= 180) return STATE_CRISIS;
      if (sys > 130 && sys >= 93) return STATE_HIGH;
      if (sys >= 93) return STATE_NORMAL;
      return STATE_LOW;

    case STATE_NORMAL:
      if (sys < 87) return STATE_LOW;
      if (sys >= 183) return STATE_CRISIS;
      if (sys > 133) return STATE_HIGH;
      return STATE_NORMAL;

    case STATE_HIGH:
      if (sys < 87) return STATE_LOW;
      if (sys <= 127) return STATE_NORMAL;
      if (sys >= 183) return STATE_CRISIS;
      return STATE_HIGH;

    case STATE_CRISIS:
      if (sys < 87) return STATE_LOW;
      if (sys <= 127) return STATE_NORMAL;
      if (sys < 175) return STATE_HIGH;
      return STATE_CRISIS;

    case STATE_FAULT:
    default:
      if (sys < 90) return STATE_LOW;
      if (sys <= 130) return STATE_NORMAL;
      if (sys < 180) return STATE_HIGH;
      return STATE_CRISIS;
  }
}

const char* stateToText(BpState st) {
  switch (st) {
    case STATE_LOW:    return "LOW";
    case STATE_NORMAL: return "NORMAL";
    case STATE_HIGH:   return "HIGH";
    case STATE_CRISIS: return "CRISIS!";
    case STATE_FAULT:  return "ERR_SNS";
  }
  return "NA";
}

void updateLeds(BpState st, unsigned long now) {
  if (st == STATE_LOW) {
    digitalWrite(ledYellow, HIGH);
    digitalWrite(ledGreen, LOW);
    digitalWrite(ledRed, LOW);
  } else if (st == STATE_NORMAL) {
    digitalWrite(ledYellow, LOW);
    digitalWrite(ledGreen, HIGH);
    digitalWrite(ledRed, LOW);
  } else if (st == STATE_HIGH) {
    digitalWrite(ledYellow, LOW);
    digitalWrite(ledGreen, LOW);
    digitalWrite(ledRed, HIGH);
  } else if (st == STATE_CRISIS) {
    digitalWrite(ledYellow, LOW);
    digitalWrite(ledGreen, LOW);
    if (now - lastBlinkMs >= 200) {
      lastBlinkMs = now;
      blinkState = !blinkState;
      digitalWrite(ledRed, blinkState ? HIGH : LOW);
    }
  } else {
    // STATE_FAULT: alternated warning between yellow and red
    digitalWrite(ledGreen, LOW);
    if (now - lastBlinkMs >= 300) {
      lastBlinkMs = now;
      blinkState = !blinkState;
      digitalWrite(ledRed, blinkState ? HIGH : LOW);
      digitalWrite(ledYellow, blinkState ? LOW : HIGH);
    }
  }
}

void loop() {
  unsigned long now = millis();

  static int adc = 0;
  static float pressureKpa = 0.0f;
  static int sysInt = 0;
  static int diaInt = 0;
  static int mapInt = 0;

  if (now - lastSampleMs >= 150) {
    lastSampleMs = now;
    adc = readMedianAdc();

    if (adc <= 1 || adc >= 1022) {
      currentState = STATE_FAULT;
    } else {
      float voltage = adc * (5.0f / 1023.0f);
      pressureKpa = ((voltage / 5.0f) + 0.095f) / 0.009f;

      float rawSys = (pressureKpa - 15.0f) * 3.0f;
      if (rawSys < 0.0f) rawSys = 0.0f;

      if (!hasValidReading || emaSys < 0.0f) {
        emaSys = rawSys;
        hasValidReading = true;
      } else {
        emaSys = 0.35f * rawSys + 0.65f * emaSys; // EMA smoothing
      }

      sysInt = (int)(emaSys + 0.5f);
      diaInt = (int)(sysInt * 0.67f);
      mapInt = (int)(diaInt + (sysInt - diaInt) / 3.0f); // MAP = DBP + (SBP - DBP)/3

      if (sysInt < minSys) minSys = sysInt;
      if (sysInt > maxSys) maxSys = sysInt;

      currentState = classifyWithHysteresis(emaSys, currentState);
    }

    Serial.print(now); Serial.print(",");
    Serial.print(adc); Serial.print(",");
    Serial.print(pressureKpa, 1); Serial.print(",");
    Serial.print(sysInt); Serial.print(",");
    Serial.print(diaInt); Serial.print(",");
    Serial.print(mapInt); Serial.print(",");
    Serial.print(hasValidReading ? minSys : -1); Serial.print(",");
    Serial.print(hasValidReading ? maxSys : -1); Serial.print(",");
    Serial.println(stateToText(currentState));
  }

  updateLeds(currentState, now);

  if (now - lastViewMs >= 3000) {
    lastViewMs = now;
    viewMode = (viewMode + 1) % 3;
  }

  if (now - lastLcdMs >= 250) {
    lastLcdMs = now;

    lcd.setCursor(0, 0);
    lcd.write(byte(0));
    lcd.print(" ");
    if (currentState == STATE_FAULT) {
      lcd.print("Sensor Fault  ");
    } else {
      lcd.print(sysInt);
      lcd.print("/");
      lcd.print(diaInt);
      lcd.print(" mmHg    ");
    }

    lcd.setCursor(0, 1);
    if (currentState == STATE_FAULT) {
      lcd.print("Check A0/VCC    ");
    } else if (viewMode == 0) {
      lcd.print("St:");
      lcd.print(stateToText(currentState));
      lcd.print("        ");
    } else if (viewMode == 1) {
      lcd.print("MAP:");
      lcd.print(mapInt);
      lcd.print(" K:");
      lcd.print((int)pressureKpa);
      lcd.print("    ");
    } else {
      lcd.print("Mn:");
      lcd.print(minSys);
      lcd.print(" Mx:");
      lcd.print(maxSys);
      lcd.print("    ");
    }
  }
}
