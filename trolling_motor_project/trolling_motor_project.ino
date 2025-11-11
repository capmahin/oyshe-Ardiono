// Advanced Trolling Motor Controller
// With safety features and remote control capability

#include <Arduino.h>

// Motor Control Pins
const int motorPWMPin = 3;     // PWM speed control
const int motorDirPin1 = 4;    // Direction control 1
const int motorDirPin2 = 5;    // Direction control 2
const int enablePin = 6;       // Motor enable

// Input Pins
const int potPin = A0;         // Speed potentiometer
const int fwdBtn = 7;          // Forward button
const int revBtn = 8;          // Reverse button
const int stopBtn = 9;         // Emergency stop
const int tempSensor = A1;     // Temperature sensor

// Status LEDs
const int powerLed = 10;       // Power indicator
const int fwdLed = 11;         // Forward indicator
const int revLed = 12;         // Reverse indicator
const int errorLed = 13;       // Error indicator

// Variables
int motorSpeed = 0;
int currentDirection = 0; // 0=stop, 1=forward, 2=reverse
bool motorEnabled = false;
unsigned long lastSafetyCheck = 0;
float motorTemperature = 0;

void setup() {
  // Initialize pins
  pinMode(motorPWMPin, OUTPUT);
  pinMode(motorDirPin1, OUTPUT);
  pinMode(motorDirPin2, OUTPUT);
  pinMode(enablePin, OUTPUT);
  
  pinMode(fwdBtn, INPUT_PULLUP);
  pinMode(revBtn, INPUT_PULLUP);
  pinMode(stopBtn, INPUT_PULLUP);
  
  pinMode(powerLed, OUTPUT);
  pinMode(fwdLed, OUTPUT);
  pinMode(revLed, OUTPUT);
  pinMode(errorLed, OUTPUT);
  
  // Initialize serial communication
  Serial.begin(9600);
  
  // Start with motor stopped
  emergencyStop();
  
  Serial.println("=== Trolling Motor Controller ===");
  Serial.println("Commands: F=Forward, R=Reverse, S=Stop");
  Serial.println("          +=Speed Up, -=Speed Down");
  Serial.println("==================================");
}

void loop() {
  // Read inputs
  readSpeedPotentiometer();
  readControlButtons();
  readSerialCommands();
  
  // Safety monitoring
  monitorSafety();
  
  // Update motor control
  updateMotorControl();
  
  // Update status display
  updateStatusDisplay();
  
  delay(50);
}

void readSpeedPotentiometer() {
  int potValue = analogRead(potPin);
  motorSpeed = map(potValue, 0, 1023, 0, 255);
}

void readControlButtons() {
  // Forward button
  if (digitalRead(fwdBtn) == LOW) {
    setMotorForward();
    delay(300); // Debounce
  }
  
  // Reverse button
  if (digitalRead(revBtn) == LOW) {
    setMotorReverse();
    delay(300); // Debounce
  }
  
  // Emergency stop button
  if (digitalRead(stopBtn) == LOW) {
    emergencyStop();
    delay(300); // Debounce
  }
}

void readSerialCommands() {
  if (Serial.available()) {
    char command = Serial.read();
    
    switch(command) {
      case 'F':
      case 'f':
        setMotorForward();
        break;
        
      case 'R':
      case 'r':
        setMotorReverse();
        break;
        
      case 'S':
      case 's':
        stopMotor();
        break;
        
      case '+':
        increaseSpeed();
        break;
        
      case '-':
        decreaseSpeed();
        break;
        
      case '?':
        printStatus();
        break;
    }
  }
}

void setMotorForward() {
  if (motorEnabled && currentDirection == 2) {
    // If reversing, stop first for safety
    stopMotor();
    delay(500);
  }
  
  motorEnabled = true;
  currentDirection = 1;
  digitalWrite(enablePin, HIGH);
  updateDirectionLEDs();
  
  Serial.println("Direction: FORWARD");
}

void setMotorReverse() {
  if (motorEnabled && currentDirection == 1) {
    // If going forward, stop first for safety
    stopMotor();
    delay(500);
  }
  
  motorEnabled = true;
  currentDirection = 2;
  digitalWrite(enablePin, HIGH);
  updateDirectionLEDs();
  
  Serial.println("Direction: REVERSE");
}

void stopMotor() {
  motorEnabled = false;
  currentDirection = 0;
  digitalWrite(enablePin, LOW);
  updateDirectionLEDs();
  
  Serial.println("Motor: STOPPED");
}

void emergencyStop() {
  motorEnabled = false;
  currentDirection = 0;
  digitalWrite(enablePin, LOW);
  analogWrite(motorPWMPin, 0);
  digitalWrite(motorDirPin1, LOW);
  digitalWrite(motorDirPin2, LOW);
  
  // Flash error LED
  digitalWrite(errorLed, HIGH);
  updateDirectionLEDs();
  
  Serial.println("!!! EMERGENCY STOP !!!");
}

void increaseSpeed() {
  motorSpeed = constrain(motorSpeed + 10, 0, 255);
  Serial.print("Speed increased to: ");
  Serial.println(motorSpeed);
}

void decreaseSpeed() {
  motorSpeed = constrain(motorSpeed - 10, 0, 255);
  Serial.print("Speed decreased to: ");
  Serial.println(motorSpeed);
}

void updateMotorControl() {
  if (motorEnabled) {
    analogWrite(motorPWMPin, motorSpeed);
    
    if (currentDirection == 1) { // Forward
      digitalWrite(motorDirPin1, HIGH);
      digitalWrite(motorDirPin2, LOW);
    } else if (currentDirection == 2) { // Reverse
      digitalWrite(motorDirPin1, LOW);
      digitalWrite(motorDirPin2, HIGH);
    }
  } else {
    analogWrite(motorPWMPin, 0);
    digitalWrite(motorDirPin1, LOW);
    digitalWrite(motorDirPin2, LOW);
  }
}

void monitorSafety() {
  // Check temperature every 2 seconds
  if (millis() - lastSafetyCheck > 2000) {
    checkMotorTemperature();
    lastSafetyCheck = millis();
  }
}

void checkMotorTemperature() {
  int tempReading = analogRead(tempSensor);
  motorTemperature = (tempReading / 1024.0) * 500; // Convert to Celsius
  
  if (motorTemperature > 80) { // Overheating protection
    Serial.println("!!! OVERHEATING - Motor disabled !!!");
    emergencyStop();
  }
}

void updateDirectionLEDs() {
  digitalWrite(powerLed, motorEnabled);
  digitalWrite(fwdLed, (currentDirection == 1));
  digitalWrite(revLed, (currentDirection == 2));
  digitalWrite(errorLed, (!motorEnabled && currentDirection == 0));
}

void updateStatusDisplay() {
  static unsigned long lastDisplay = 0;
  
  if (millis() - lastDisplay > 1000) {
    Serial.print("Status: ");
    Serial.print("Speed=");
    Serial.print(motorSpeed);
    Serial.print(" Temp=");
    Serial.print(motorTemperature);
    Serial.print("C Dir=");
    
    switch(currentDirection) {
      case 0: Serial.println("STOP"); break;
      case 1: Serial.println("FORWARD"); break;
      case 2: Serial.println("REVERSE"); break;
    }
    
    lastDisplay = millis();
  }
}

void printStatus() {
  Serial.println("\n=== MOTOR STATUS ===");
  Serial.print("Enabled: ");
  Serial.println(motorEnabled ? "YES" : "NO");
  Serial.print("Speed: ");
  Serial.println(motorSpeed);
  Serial.print("Temperature: ");
  Serial.print(motorTemperature);
  Serial.println("°C");
  Serial.print("Direction: ");
  
  switch(currentDirection) {
    case 0: Serial.println("STOPPED"); break;
    case 1: Serial.println("FORWARD"); break;
    case 2: Serial.println("REVERSE"); break;
  }
  Serial.println("==================\n");
}