

#include <Servo.h>
#include <SoftwareSerial.h>

const uint8_t ENA = 5, IN1 = 4, IN2 = 7;
const uint8_t ENB = 6, IN3 = 8, IN4 = 12;
const uint8_t SERVO_PINS[5] = {3, 9, 10, 11, A0};

SoftwareSerial link(2, 13);  

const uint8_t NUM_SERVOS = 5;
Servo servos[NUM_SERVOS];

int servoAngle[NUM_SERVOS] = {90, 90, 90, 90, 90};
const int SERVO_MIN[NUM_SERVOS] = {0, 15, 0, 0, 30};
const int SERVO_MAX[NUM_SERVOS] = {180, 165, 180, 180, 150};


uint8_t driveSpeed = 200;
unsigned long lastDriveCmd = 0;
const unsigned long DRIVE_TIMEOUT_MS = 600;
bool driving = false;

char lineBuf[24];
uint8_t lineLen = 0;

void setMotor(uint8_t en, uint8_t a, uint8_t b, int dir) {
  
  if (dir == 0) {
    digitalWrite(a, LOW);
    digitalWrite(b, LOW);
    analogWrite(en, 0);
  } else {
    digitalWrite(a, dir > 0 ? HIGH : LOW);
    digitalWrite(b, dir > 0 ? LOW : HIGH);
    analogWrite(en, driveSpeed);
  }
}

void drive(int left, int right) {
  setMotor(ENA, IN1, IN2, left);
  setMotor(ENB, IN3, IN4, right);
  driving = (left != 0 || right != 0);
  lastDriveCmd = millis();
}

void setServo(uint8_t idx, int angle) {
  if (idx >= NUM_SERVOS) return;
  angle = constrain(angle, SERVO_MIN[idx], SERVO_MAX[idx]);
  servoAngle[idx] = angle;
  servos[idx].write(angle);
}

void handleLine(const char *s) {
  switch (s[0]) {
    case 'F': drive(1, 1);   break;
    case 'B': drive(-1, -1); break;
    case 'L': drive(-1, 1);  break;  
    case 'R': drive(1, -1);  break;  
    case 'S': drive(0, 0);   break;
    case 'V': {
      int v = atoi(s + 1);
      driveSpeed = constrain(v, 0, 255);
      break;
    }
    case 'A': {
      const char *comma = strchr(s, ',');
      if (comma) setServo(atoi(s + 1), atoi(comma + 1));
      break;
    }
    default: break;  
  }
}

void setup() {
  pinMode(ENA, OUTPUT); pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  drive(0, 0);

  for (uint8_t i = 0; i < NUM_SERVOS; i++) {
    servos[i].attach(SERVO_PINS[i]);
    servos[i].write(servoAngle[i]);
    delay(150);  
  }

  link.begin(9600);
  Serial.begin(115200);  
  Serial.println(F("Arm car ready"));
}

void loop() {
  while (link.available()) {
    char c = link.read();
    if (c == '\n' || c == '\r') {
      if (lineLen > 0) {
        lineBuf[lineLen] = '\0';
        handleLine(lineBuf);
        lineLen = 0;
      }
    } else if (lineLen < sizeof(lineBuf) - 1) {
      lineBuf[lineLen++] = c;
    } else {
      lineLen = 0;  
    }
  }

  
  if (driving && millis() - lastDriveCmd > DRIVE_TIMEOUT_MS) {
    drive(0, 0);
  }
}
