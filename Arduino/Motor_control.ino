#include <Servo.h>


// Protocol (one line per command, 115200 baud):
//   M,<pwm>,<angle>\n
//   pwm   : -255..255  (positive = forward, negative = reverse)
//   angle : 0..180     (servo angle, 90 = center)
// Failsafe: motor stops if no valid command arrives for 500 ms.


const int RPWM = 5;
const int LPWM = 6;
const int REN  = 7;
const int LEN  = 8;
const int SERVO_PIN = 3;


const unsigned long TIMEOUT_MS = 500;


Servo steering;
unsigned long lastCmdMs = 0;


char buf[32];
uint8_t bufLen = 0;


void setMotor(int pwm) {
 pwm = constrain(pwm, -255, 255);
 if (pwm >= 0) {
   analogWrite(RPWM, pwm);
   analogWrite(LPWM, 0);
 } else {
   analogWrite(RPWM, 0);
   analogWrite(LPWM, -pwm);
 }
}


void handleLine(char *line) {
 if (line[0] != 'M' || line[1] != ',') return;


 char *p = line + 2;
 char *comma = strchr(p, ',');
 if (!comma) return;
 *comma = '\0';


 int pwm = atoi(p);
 int angle = atoi(comma + 1);


 setMotor(pwm);
 steering.write(constrain(angle, 0, 180));
 lastCmdMs = millis();
}


void setup() {
 Serial.begin(115200);


 pinMode(RPWM, OUTPUT);
 pinMode(LPWM, OUTPUT);
 pinMode(REN, OUTPUT);
 pinMode(LEN, OUTPUT);
 digitalWrite(REN, HIGH);
 digitalWrite(LEN, HIGH);


 steering.attach(SERVO_PIN);
 steering.write(90);
 setMotor(0);


 lastCmdMs = millis();
}


void loop() {
 while (Serial.available()) {
   char c = Serial.read();
   if (c == '\n') {
     buf[bufLen] = '\0';
     handleLine(buf);
     bufLen = 0;
   } else if (c != '\r') {
     if (bufLen < sizeof(buf) - 1) buf[bufLen++] = c;
     else bufLen = 0;  // overflow, drop line
   }
 }


 // Failsafe: stop the motor if the computer goes quiet
 if (millis() - lastCmdMs > TIMEOUT_MS) {
   setMotor(0);
 }
}
