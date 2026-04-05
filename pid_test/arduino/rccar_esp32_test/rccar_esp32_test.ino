#define PIN_IR_L 2
#define PIN_IR_R 3
#define PIN_MOT_L_F 5
#define PIN_MOT_L_B 6
#define PIN_MOT_R_F 10
#define PIN_MOT_R_B 11

int lap_count = 0;
bool on_marker = false;
bool is_running = false; // 웹에서 시작 신호를 받아야 동작

void setup() {
  Serial.begin(115200); // ESP32와 통신
  pinMode(PIN_IR_L, INPUT);
  pinMode(PIN_IR_R, INPUT);
  pinMode(PIN_MOT_L_F, OUTPUT); pinMode(PIN_MOT_L_B, OUTPUT);
  pinMode(PIN_MOT_R_F, OUTPUT); pinMode(PIN_MOT_R_B, OUTPUT);
}

void loop() {
  // ESP32로부터 명령 수신 (start/stop)
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    if (cmd == "START") is_running = true;
    if (cmd == "STOP") is_running = false;
  }

  if (!is_running) {
    stopMotors();
    return;
  }

  int val_L = digitalRead(PIN_IR_L);
  int val_R = digitalRead(PIN_IR_R);

  // 마커 감지 로직
  if (val_L == HIGH && val_R == HIGH) {
    if (!on_marker) {
      lap_count++;
      on_marker = true;
    }
    moveForward();
  } else {
    on_marker = false;
    if (val_L == HIGH) turnLeft();
    else if (val_R == HIGH) turnRight();
    else moveForward();
  }

  // 데이터 전송 (JSON 형식으로 ESP32에 보냄)
  // 형식: L:0,R:1,Lap:2
  Serial.print("L:"); Serial.print(val_L);
  Serial.print(",R:"); Serial.print(val_R);
  Serial.print(",Lap:"); Serial.println(lap_count);

  if (lap_count >= 5) {
    is_running = false;
    Serial.println("COMPLETE");
  }
  delay(50); // 통신 과부하 방지
}

// moveForward, turnLeft, turnRight, stopMotors 함수는 기존 코드와 동일
void moveForward() { analogWrite(PIN_MOT_L_F, 200); analogWrite(PIN_MOT_L_B, 0); analogWrite(PIN_MOT_R_F, 255); analogWrite(PIN_MOT_R_B, 0); }
void turnLeft() { analogWrite(PIN_MOT_L_F, 80); analogWrite(PIN_MOT_L_B, 0); analogWrite(PIN_MOT_R_F, 200); analogWrite(PIN_MOT_R_B, 0); }
void turnRight() { analogWrite(PIN_MOT_L_F, 200); analogWrite(PIN_MOT_L_B, 0); analogWrite(PIN_MOT_R_F, 160); analogWrite(PIN_MOT_R_B, 0); }
void stopMotors() { analogWrite(PIN_MOT_L_F, 0); analogWrite(PIN_MOT_L_B, 0); analogWrite(PIN_MOT_R_F, 0); analogWrite(PIN_MOT_R_B, 0); }