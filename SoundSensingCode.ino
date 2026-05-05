#define DIR_CLK   4
#define DIR_EN    7
#define DATA      8
#define DIR_LATCH 12
#define PWM2A     11
#define PWM2B     3
#define PWM0A     6
#define PWM0B     5

const int Right_Rotate = 149;
const int Left_Rotate  = 106;
const int Stop         = 0;
const int SPIN_SPEED   = 100;

const float MS_PER_DEGREE_CW  = 7.64;
const float MS_PER_DEGREE_CCW = 8.33;

const int micPins[3] = {A0, A1, A2};
int threshold = 30;
unsigned long lastClap = 0;
int lockout = 150;
int baseline = 600;
int count = 0;

const float micX[3] = {cos(4*PI/3), cos(0), cos(2*PI/3)};
const float micY[3] = {sin(4*PI/3), sin(0), sin(2*PI/3)};

void Motor(int Dir, int s1, int s2, int s3, int s4) {
  analogWrite(PWM2A, s1);
  analogWrite(PWM2B, s2);
  analogWrite(PWM0A, s3);
  analogWrite(PWM0B, s4);
  digitalWrite(DIR_LATCH, LOW);
  shiftOut(DATA, DIR_CLK, MSBFIRST, Dir);
  digitalWrite(DIR_LATCH, HIGH);
}

void stopMotors() {
  Motor(Stop, 0, 0, 0, 0);
}

void spinToAngle(float angle) {
  if (angle > 180) angle -= 360;
  if (abs(angle) < 10) {
    Serial.println("Already facing sound");
    return;
  }

  float spinMs;
  int dir;

  if (angle > 0) {
    spinMs = angle * MS_PER_DEGREE_CW;
    dir = Right_Rotate;
    Serial.print("Spinning CW ");
  } else {
    spinMs = abs(angle) * MS_PER_DEGREE_CCW;
    dir = Left_Rotate;
    Serial.print("Spinning CCW ");
  }

  Serial.print(abs(angle), 1);
  Serial.print("° for ");
  Serial.print(spinMs);
  Serial.println("ms");

  Motor(dir, SPIN_SPEED, SPIN_SPEED, SPIN_SPEED, SPIN_SPEED);
  delay(spinMs);
  stopMotors();
}

void setup() {
  pinMode(DIR_CLK,   OUTPUT);
  pinMode(DATA,      OUTPUT);
  pinMode(DIR_EN,    OUTPUT);
  pinMode(DIR_LATCH, OUTPUT);
  pinMode(PWM2A,     OUTPUT);
  pinMode(PWM2B,     OUTPUT);
  pinMode(PWM0A,     OUTPUT);
  pinMode(PWM0B,     OUTPUT);
  digitalWrite(DIR_EN, LOW);
  Serial.begin(2000000);
  stopMotors();
  Serial.println("Listening for clap...");
}

void loop() {
  int vals[3];
  for (int i = 0; i < 3; i++) {
    vals[i] = max(0, abs(analogRead(micPins[i]) - baseline));
  }

  int maxDelta = 0;
  bool triggered = false;
  for (int i = 0; i < 3; i++) {
    if (vals[i] > threshold) triggered = true;
    if (vals[i] > maxDelta) maxDelta = vals[i];
  }

  if (triggered && (millis() - lastClap) > lockout) {
    lastClap = millis();

    float sumX = 0, sumY = 0;
    for (int i = 0; i < 3; i++) {
      sumX += micX[i] * vals[i];
      sumY += micY[i] * vals[i];
    }

    float angle = atan2(sumY, sumX) * 180.0 / PI;
    if (angle < 0) angle += 360;

    count++;
    Serial.print(count);
    Serial.print(" | angle: ");
    Serial.print(angle, 1);
    Serial.print("° | deltas: ");
    Serial.print(vals[0]); Serial.print(" ");
    Serial.print(vals[1]); Serial.print(" ");
    Serial.println(vals[2]);

    spinToAngle(angle);
    Serial.println("Done - listening...");
  }
}