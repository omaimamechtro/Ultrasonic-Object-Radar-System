/*
  Ultrasonic Radar
  ESP32 DevKit V1 + HC-SR04 + 16x2 parallel LCD + servo
  + red/green LEDs + active buzzer + start/stop push button

  Press the button once -> radar ON, press again -> radar OFF.
  The radar starts in the OFF state after power-up.

  Libraries: LiquidCrystal (built in), ESP32Servo

  Pins:
    HC-SR04 TRIG -> GPIO 5
    HC-SR04 ECHO -> GPIO 18  (through 1k/2k voltage divider)
    LCD RS -> 23, E -> 22, D4 -> 21, D5 -> 19, D6 -> 4, D7 -> 27
    Servo signal -> GPIO 26
    Green LED    -> GPIO 25  (via 220 ohm)
    Red LED      -> GPIO 33  (via 220 ohm)
    Buzzer (+)   -> GPIO 32  (active buzzer, other pin to GND)
    Push button  -> GPIO 14 and GND  (internal pull-up, no resistor needed)
*/

#include <LiquidCrystal.h>

#define USE_SERVO 1          // set to 0 if you have no servo (fixed sensor)

#if USE_SERVO
  #include <ESP32Servo.h>
  Servo radarServo;
  const int SERVO_PIN = 26;
#endif

const int TRIG_PIN = 5;
const int ECHO_PIN = 18;

const float MAX_RANGE_CM = 200.0;   // ignore anything beyond this
const float MIN_RANGE_CM = 10.0;    // ignore anything closer than this
const float ALERT_CM     = 30.0;    // adds "!" on the LCD

const int GREEN_LED_PIN = 25;
const int RED_LED_PIN   = 33;
const float LED_SWITCH_CM = 100.0;  // closer than this = red zone

const int BUZZER_PIN = 32;
const int BEEP_MS    = 60;          // length of each beep

const int BUTTON_PIN = 14;          // button between GPIO 14 and GND

//                RS  E  D4  D5  D6  D7
LiquidCrystal lcd(23, 22, 21, 19, 4, 27);

// ---- push button handling (interrupt, so a short press is never missed) ----
volatile bool buttonPressed = false;
volatile unsigned long lastEdge = 0;
bool radarEnabled = false;          // radar starts OFF
int state = -1;                     // -1 = just started, 0 = OFF, 1 = ON

void IRAM_ATTR onButton() {
  unsigned long now = millis();
  // Count only a press (pin LOW) that comes at least 50 ms after the previous edge.
  // Edges closer together than that are contact bounce and are ignored.
  if (now - lastEdge > 50 && digitalRead(BUTTON_PIN) == LOW) {
    buttonPressed = true;
  }
  lastEdge = now;
}

// Returns true if the radar should be running. Each button press flips it.
bool radarOn() {
  if (buttonPressed) {
    buttonPressed = false;
    radarEnabled = !radarEnabled;
  }
  return radarEnabled;
}

float readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 12000);  // ~200 cm timeout
  if (duration == 0) return -1;
  float cm = duration * 0.0343 / 2.0;                       // speed of sound 343 m/s
  if (cm > MAX_RANGE_CM || cm < MIN_RANGE_CM) return -1;
  return cm;
}

// Average of 3 readings for stability
float readStable() {
  float sum = 0;
  int n = 0;
  for (int i = 0; i < 3; i++) {
    float d = readDistanceCm();
    if (d > 0) { sum += d; n++; }
    delay(10);
  }
  return n ? sum / n : -1;
}

// Red LED + beep when closer than 100 cm, otherwise green LED
void updateOutputs(float cm) {
  bool near = (cm > 0 && cm < LED_SWITCH_CM);

  digitalWrite(RED_LED_PIN, near ? HIGH : LOW);
  digitalWrite(GREEN_LED_PIN, near ? LOW : HIGH);

  if (near) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(BEEP_MS);
    digitalWrite(BUZZER_PIN, LOW);
  } else {
    digitalWrite(BUZZER_PIN, LOW);
  }
}

void showReading(int angle, float cm) {
  updateOutputs(cm);
  Serial.printf("%d,%.1f\n", angle, cm);   // angle,distance (-1 = nothing detected)

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Ang:");
  lcd.print(angle);
  lcd.print((char)223);          // degree symbol
  lcd.print(" ULTRA RDR");

  lcd.setCursor(0, 1);
  if (cm < 0) {
    lcd.print("Clear / no object");
  } else {
    lcd.print("Dist:");
    lcd.print(cm, 1);
    lcd.print("cm ");
    if (cm < ALERT_CM) lcd.print("!");
  }
}

// Everything off while the radar is OFF
void enterStandby() {
  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(GREEN_LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
#if USE_SERVO
  radarServo.write(90);
#endif
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Radar OFF");
  lcd.setCursor(0, 1);
  lcd.print("Press to start");
}

void enterRunning() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Radar ON");
  delay(300);
}

#if USE_SERVO
// One servo step. Returns false if the button turned the radar OFF.
bool step(int angle) {
  if (!radarOn()) return false;
  radarServo.write(angle);
  delay(60);                       // let servo settle
  showReading(angle, readStable());
  return true;
}
#endif

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  digitalWrite(BUZZER_PIN, LOW);

  lcd.begin(16, 2);
  lcd.setCursor(0, 0);
  lcd.print("Ultrasonic Radar");
  lcd.setCursor(0, 1);
  lcd.print("Starting...");

#if USE_SERVO
  radarServo.setPeriodHertz(50);
  radarServo.attach(SERVO_PIN, 500, 2400);
  radarServo.write(90);
#endif
  delay(1500);

  buttonPressed = false;           // ignore any press during start-up
  attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), onButton, CHANGE);
}

void loop() {
  if (!radarOn()) {
    if (state != 0) { enterStandby(); state = 0; }
    delay(20);
    return;
  }
  if (state != 1) { enterRunning(); state = 1; }

#if USE_SERVO
  for (int a = 15; a <= 165; a += 5) {
    if (!step(a)) return;
  }
  for (int a = 165; a >= 15; a -= 5) {
    if (!step(a)) return;
  }
#else
  showReading(90, readStable());
  delay(200);
#endif
}
