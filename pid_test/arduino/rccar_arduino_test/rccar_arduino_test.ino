#include <TimerOne.h> // TimerOne 라이브러리 설치 필요

/**
 * RC Car Uno - Timer Interrupt & High-Speed Counting
 */
const int L_IA = 10; const int L_IB = 11;
const int R_IA = 5;  const int R_IB = 6; 
const int L_ENC_PIN = 2; const int R_ENC_PIN = 3; 

volatile long leftEncoderCount = 0; 
volatile long rightEncoderCount = 0; 
volatile int leftDir = 1; volatile int rightDir = 1; 

const double WHEEL_DIAMETER = 6.7; 
const double PPR = 40.0;           
const double TARGET_DISTANCE_CM = 190.0; 
long targetTicks = 0; 
volatile bool isGoalReached = false;

// PID 및 모니터링 변수
volatile double Kp = 55.0, Ki = 1.2, Kd = 2.5; 
volatile double error = 0, lastError = 0, integral = 0;
volatile double pTerm = 0, iTerm = 0, dTerm = 0;
volatile int currentLPWM = 0;

int baseSpeed = 160; 
volatile char currentCmd = 'S'; 

unsigned long lastSendTime = 0;
const int sendInterval = 100; 

void setup() {
  Serial.begin(115200); 
  Serial.setTimeout(5);

  pinMode(L_IA, OUTPUT); pinMode(L_IB, OUTPUT);
  pinMode(R_IA, OUTPUT); pinMode(R_IB, OUTPUT);
  
  pinMode(L_ENC_PIN, INPUT_PULLUP);
  pinMode(R_ENC_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(L_ENC_PIN), countLeft, RISING);
  attachInterrupt(digitalPinToInterrupt(R_ENC_PIN), countRight, RISING);

  targetTicks = (long)((TARGET_DISTANCE_CM / (WHEEL_DIAMETER * 3.14159)) * PPR);

  Timer1.initialize(30000); 
  Timer1.attachInterrupt(controlLoop); 
}

void countLeft() { leftEncoderCount += leftDir; }
void countRight() { rightEncoderCount += rightDir; }

void controlLoop() {
  if (isGoalReached || (currentCmd != 'U' && currentCmd != 'D')) return;

  if ((abs(leftEncoderCount) + abs(rightEncoderCount)) / 2 >= targetTicks) {
    stopMotors();
    isGoalReached = true;
    currentCmd = 'S';
    return;
  }

  error = (double)abs(rightEncoderCount) - (double)abs(leftEncoderCount);
  integral = constrain(integral + error, -150, 150); 
  
  pTerm = Kp * error;
  iTerm = Ki * integral;
  dTerm = Kd * (error - lastError);
  
  double output = pTerm + iTerm + dTerm;

  // ✅ 여기만 수정됨 (120~200 제한)
  currentLPWM = constrain(baseSpeed + (int)output, 70
  , 200); 
  
  if (currentCmd == 'U') {
    analogWrite(L_IA, 0); analogWrite(L_IB, currentLPWM);
    analogWrite(R_IA, baseSpeed); analogWrite(R_IB, 0);
  } else if (currentCmd == 'D') {
    analogWrite(L_IA, currentLPWM); analogWrite(L_IB, 0);
    analogWrite(R_IA, 0); analogWrite(R_IB, baseSpeed);
  }

  lastError = error;
}

void loop() {
  if (Serial.available() > 0) {
    char c = Serial.peek(); 
    if (c == 'P') { 
      Serial.read(); Kp = Serial.parseFloat();
      if (Serial.peek() == 'I') { Serial.read(); Ki = Serial.parseFloat(); }
      if (Serial.peek() == 'D') { Serial.read(); Kd = Serial.parseFloat(); }
      Serial.println("ACK:PID_UPDATED");
    } else if (c == 'Z') { Serial.read(); resetVars(); isGoalReached = false; }
    else {
      char cmd = Serial.read();
      if (cmd == 'U' || cmd == 'D' || cmd == 'L' || cmd == 'R' || cmd == 'S') {
        if (cmd == 'U') { resetVars(); isGoalReached = false; }
        currentCmd = cmd;
        handleCommand(currentCmd);
      }
    }
  }

  unsigned long currentTime = millis();
  if (currentTime - lastSendTime >= sendInterval) {
    sendData();
    lastSendTime = currentTime;
  }
}

void sendData() {
    static long lastL = 0, lastR = 0;
    long currentL = leftEncoderCount;
    long currentR = rightEncoderCount;
    
    long dL = abs(currentL - lastL);
    long dR = abs(currentR - lastR);
    float spdL = (dL / PPR) * (WHEEL_DIAMETER * 3.14159 * 0.01) / 0.1;
    float spdR = (dR / PPR) * (WHEEL_DIAMETER * 3.14159 * 0.01) / 0.1;
    float dist = ((abs(currentL) + abs(currentR)) / 2.0 / PPR) * (WHEEL_DIAMETER * 3.14159);

    Serial.print(currentL); Serial.print(",");
    Serial.print(currentR); Serial.print(",");
    Serial.print(spdL, 2); Serial.print(",");
    Serial.print(spdR, 2); Serial.print(",");
    Serial.print(dist, 1); Serial.print(",");
    Serial.print(pTerm, 2); Serial.print(",");
    Serial.print(iTerm, 2); Serial.print(",");
    Serial.print(dTerm, 2); Serial.print(",");
    Serial.println(currentLPWM); 

    lastL = currentL; lastR = currentR;
}

void resetVars() {
  noInterrupts();
  leftEncoderCount = 0; rightEncoderCount = 0;
  integral = 0; lastError = 0;
  interrupts();
}

void stopMotors() {
  analogWrite(L_IA, 0); analogWrite(L_IB, 0);
  analogWrite(R_IA, 0); analogWrite(R_IB, 0);
  currentLPWM = 0;
}

void handleCommand(char cmd) {
  if (isGoalReached && cmd != 'S' && cmd != 'U') return; 
  switch (cmd) {
    case 'U': leftDir = 1; rightDir = 1; break;
    case 'D': leftDir = -1; rightDir = -1; break;
    case 'L': leftDir = -1; rightDir = 1; analogWrite(L_IA, baseSpeed); analogWrite(L_IB, 0); analogWrite(R_IA, baseSpeed); analogWrite(R_IB, 0); break;
    case 'R': leftDir = 1; rightDir = -1; analogWrite(L_IA, 0); analogWrite(L_IB, baseSpeed); analogWrite(R_IA, 0); analogWrite(R_IB, baseSpeed); break;
    default: stopMotors(); break;
  }
}