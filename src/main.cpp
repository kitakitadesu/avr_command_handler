#include <Arduino.h>
#include <Servo.h>

// ----------------- Pins & Config -----------------
// Adapted for Arduino Uno
const int in1 = 2;
const int in2 = 4;
const int pwm1 = 3; // PWM Pin

const int in3 = 7;
const int in4 = 8;
const int pwm2 = 5; // PWM Pin

const int servo1Pin = 9;
const int servo2Pin = 10;

// ----------------- Classes -----------------

class Motor {
private:
    int pinIn1, pinIn2, pinPwm;

public:
    Motor(int in1, int in2, int pwm) 
        : pinIn1(in1), pinIn2(in2), pinPwm(pwm) {}

    void begin() {
        pinMode(pinIn1, OUTPUT);
        pinMode(pinIn2, OUTPUT);
        pinMode(pinPwm, OUTPUT);
    }

    void drive(const char* dir, int speed) {
        if (strcmp(dir, "forward") == 0) {
            digitalWrite(pinIn1, HIGH); digitalWrite(pinIn2, LOW);
        } else if (strcmp(dir, "backward") == 0) {
            digitalWrite(pinIn1, LOW); digitalWrite(pinIn2, HIGH);
        } else {
            digitalWrite(pinIn1, LOW); digitalWrite(pinIn2, LOW);
            speed = 0;
        }
        // Arduino Uno uses analogWrite for PWM (0-255)
        analogWrite(pinPwm, constrain(speed, 0, 255));
    }
};

class Robot {
private:
    Motor leftMotor;
    Motor rightMotor;
    Servo servo1;
    Servo servo2;
    int servo1Angle;
    bool initialized;

    // State for speed_up
    String currentLDir;
    String currentRDir;
    int currentLSpeed;
    int currentRSpeed;

public:
    Robot() : leftMotor(in1, in2, pwm1),
              rightMotor(in3, in4, pwm2),
              servo1Angle(90), initialized(false),
              currentLDir("stop"), currentRDir("stop"),
              currentLSpeed(0), currentRSpeed(0) {}

    void begin() {
        if (initialized) return;
        
        leftMotor.begin();
        rightMotor.begin();
        
        servo1.attach(servo1Pin);
        servo1.write(servo1Angle);
        
        servo2.attach(servo2Pin);
        servo2.write(90);
        
        initialized = true;
    }

    void move(const char* ldir, const char* rdir, int lspeed, int rspeed) {
        Serial.print("Robot Move: L="); Serial.print(ldir);
        Serial.print("("); Serial.print(lspeed);
        Serial.print(") R="); Serial.print(rdir);
        Serial.print("("); Serial.print(rspeed);
        Serial.println(")");
        
        currentLDir = ldir;
        currentRDir = rdir;
        currentLSpeed = lspeed;
        currentRSpeed = rspeed;

        leftMotor.drive(ldir, lspeed);
        rightMotor.drive(rdir, rspeed);
    }

    void adjustSpeed(int delta) {
        int newLSpeed = constrain(currentLSpeed + delta, 0, 255);
        int newRSpeed = constrain(currentRSpeed + delta, 0, 255);
        
        Serial.print("Speed Adjust: "); Serial.print(delta);
        Serial.print(" -> L="); Serial.print(newLSpeed);
        Serial.print(" R="); Serial.println(newRSpeed);

        // Update state and motors
        currentLSpeed = newLSpeed;
        currentRSpeed = newRSpeed;
        
        leftMotor.drive(currentLDir.c_str(), currentLSpeed);
        rightMotor.drive(currentRDir.c_str(), currentRSpeed);
    }

    void setServo1(int angle) {
        Serial.print("Servo1: "); Serial.println(angle);
        angle = constrain(angle, 0, 180);
        servo1Angle = angle;
        servo1.write(angle);
    }

    void spinServo2() {
        Serial.println("Servo2: Spin");
        servo2.write(180);
        delay(800);
        servo2.write(90);
        delay(100);
    }
};

// Global robot instance
Robot robot;

void onMessage(String message) {
    robot.begin(); // Ensure initialized on first message

    message.trim();
    int separatorIndex = message.indexOf(':');
    
    String cmd;
    int param = 0;

    if (separatorIndex == -1) {
        cmd = message;
    } else {
        cmd = message.substring(0, separatorIndex);
        param = message.substring(separatorIndex + 1).toInt();
    }

    if (cmd == "forward") {
        robot.move("forward", "forward", param, param);
    } else if (cmd == "backward") {
        robot.move("backward", "backward", param, param);
    } else if (cmd == "left") {
        robot.move("backward", "forward", param, param);
    } else if (cmd == "right") {
        robot.move("forward", "backward", param, param);
    } else if (cmd == "stop") {
        robot.move("stop", "stop", 0, 0);
    } else if (cmd == "speed_up") {
        robot.adjustSpeed(param);
    } else if (cmd == "servo1") {
        robot.setServo1(param);
    } else if (cmd == "servo2") {
        robot.spinServo2();
    }
}

void setup() {
    Serial.begin(115200);
    robot.begin();
    Serial.println("System Initialized");
}

void loop() {
    if (Serial.available() > 0) {
        String message = Serial.readStringUntil('\n');
        if (message.length() > 0) {
            onMessage(message);
        }
    }
}
