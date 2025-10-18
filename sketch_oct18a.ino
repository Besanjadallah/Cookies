#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>
#include <max6675.h>

// LCD configuration
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Keypad configuration
const byte ROWS = 4;
const byte COLS = 4;
char keys[ROWS][COLS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  
  {'*', '0', '#', 'D'}
};
byte rowPins[ROWS] = {33, 35, 37, 39};
byte colPins[COLS] = {31, 29, 27, 25};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// MAX6675 sensor configuration
const int sckPin = 36;
const int csPin = 34;
const int soPin = 32;
MAX6675 thermocouple(sckPin, csPin, soPin);

// System variables
String correctPassword = "1234";
String enteredPassword = "";
String enteredTemperature = "";
String enteredCookies = "";
int targetTemperature = 0;
int cookiesCount = 0;
bool chocolateChoice = false;
bool passwordCorrect = false;
bool enteringTemperature = false;
bool enteringCookies = false;
bool temperatureSet = false;

// Stepper motor configuration (first motor)
const int stepPin1 = 22;
const int dirPin1 = 23;
const int enablePin1 = 24;

// Stepper motor configuration (second motor)
const int stepPin2 = 26;
const int dirPin2 = 28;
const int enablePin2 = 30;

// Relay configuration (third motor)
const int relayPin = 13;  // Pin for relay control

// Motor control pins (DC motor)
const int motorEnablePin = 47; // PWM pin to control motor speed
const int motorIn1Pin = 44;    // Motor control pin 1 for direction
const int motorIn2Pin = 45;    // Motor control pin 2 for direction

// IBT-2 Motor Pins
const int R_IS = 2;
const int R_EN = 3;
const int R_PWM = 4;
const int L_IS = 5;
const int L_EN = 6;
const int L_PWM = 7;

// LDR Pins
const int LDR1_Pin = 8;
const int LDR2_Pin = 9;

// Stop variables
unsigned long stopTime = 0;
const long stopDuration = 15000;  // Stop for 15 seconds
bool motorStopped = false;  // Track motor state
bool stepperActivated = false;  // Prevent stepper from running more than once

// Stepper Motor
const int stepPin = 38;
const int dirPin = 40;
const int enablePin = 42;
const int stepDelay = 6000;  // Step delay (microseconds)
const int stepperRunTime = 1000;  // Stepper run time (milliseconds)


void setup() {
  Serial.begin(9600);
  lcd.begin(16, 2);
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Enter Password:");

  // Setup first stepper motor pins
  pinMode(stepPin1, OUTPUT);
  pinMode(dirPin1, OUTPUT);
  pinMode(enablePin1, OUTPUT);
  
  // Setup second stepper motor pins
  pinMode(stepPin2, OUTPUT);
  pinMode(dirPin2, OUTPUT);
  pinMode(enablePin2, OUTPUT);
  
  // Setup relay pin
  pinMode(relayPin, OUTPUT);
  
  // Setup motor control pins
  pinMode(motorEnablePin, OUTPUT);
  pinMode(motorIn1Pin, OUTPUT);
  pinMode(motorIn2Pin, OUTPUT);
  
  // Setup IBT-2 motor control pins
  pinMode(R_EN, OUTPUT);
  pinMode(R_PWM, OUTPUT);
  pinMode(L_EN, OUTPUT);
  pinMode(L_PWM, OUTPUT);
  
  // Setup LDR pins
  pinMode(LDR1_Pin, INPUT);
  pinMode(LDR2_Pin, INPUT);
  
  digitalWrite(R_EN, HIGH);
  digitalWrite(L_EN, HIGH);

  // Setup stepper motor pins
  pinMode(stepPin, OUTPUT);
  pinMode(dirPin, OUTPUT);
  pinMode(enablePin, OUTPUT);
  digitalWrite(enablePin, LOW); // Enable stepper motor

  startMotors();  // Start main motors at the beginning
}

void loop() {
  char key = keypad.getKey();
  
  if (key) {
    if (!passwordCorrect) {
      handlePasswordEntry(key);
    } else if (enteringCookies) {
      handleCookiesEntry(key);
    } else if (enteringTemperature) {
      handleTemperatureEntry(key);
    }
  }
  
  if (temperatureSet) {
    monitorTemperature();
  }

  // مراقبة الـ LDR2
  int ldr2Value = digitalRead(LDR2_Pin);  // قراءة قيمة الـ LDR2
  if (ldr2Value == HIGH) {  // إذا تم استشعار الضوء (أو الظلام)
    runStepperMotor();      // تشغيل الـ Stepper Motor
    stopIBT2Motor();        // إيقاف الـ IBT-2 Motor
  }
}

void handlePasswordEntry(char key) {
  if (key == '9') {
    checkPassword();
  } else if (key == '*') {
    enteredPassword = "";
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Enter Password:");
  } else {
    enteredPassword += key;
    lcd.setCursor(0, 1);
    lcd.print(enteredPassword);
  }
}

void handleCookiesEntry(char key) {
  if (key >= '0' && key <= '9') {
    enteredCookies += key;
    lcd.setCursor(0, 1);
    lcd.print(enteredCookies);
  } else if (key == '#') {
    cookiesCount = enteredCookies.toInt();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Cookies: " + String(cookiesCount));
    delay(1000);
    
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Set Temp:");
    lcd.setCursor(0, 1);
    lcd.print("Press # to save");
    enteringCookies = false;
    enteringTemperature = true;
    enteredCookies = "";
  }
}

void handleTemperatureEntry(char key) {
  if (key >= '0' && key <= '9') {
    enteredTemperature += key;
    lcd.setCursor(0, 1);
    lcd.print(enteredTemperature + " C ");
  } else if (key == '#') {
    targetTemperature = enteredTemperature.toInt();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Temp Set: " + String(targetTemperature) + " C");
    Serial.println("Target Temperature Set: " + String(targetTemperature) + " C");
    temperatureSet = true;
    enteringTemperature = false;
    delay(2000);
    
    // Start stepper motor 1
    startStepperMotor1();
  }
}

void monitorTemperature() {
  float currentTemperature = thermocouple.readCelsius();
  Serial.print("Current Temperature: ");
  Serial.print(currentTemperature);
  Serial.println(" C");
  
  if (currentTemperature >= targetTemperature) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Reached: " + String(targetTemperature) + " C");
    Serial.println("Target Temperature Reached!");
    delay(5000);
    resetSystem();
  }
  delay(1000);
}

void checkPassword() {
  lcd.clear();
  lcd.setCursor(0, 0);
  if (enteredPassword == correctPassword) {
    lcd.print("Access Granted");
    passwordCorrect = true;
    delay(2000);
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Enter Cookies:");
    lcd.setCursor(0, 1);
    lcd.print("Press # to save");
    enteringCookies = true;
    enteredCookies = "";
  } else {
    lcd.print("Access Denied");
    delay(2000);
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Enter Password:");
    enteredPassword = "";
  }
}

void resetSystem() {
  passwordCorrect = false;
  enteredPassword = "";
  cookiesCount = 0;
  chocolateChoice = false;
  enteringCookies = false;
  enteringTemperature = false;
  temperatureSet = false;
  targetTemperature = 0;
  
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Enter Password:");

  // Start second motor control code
  startMotorControl();
}

void startStepperMotor1() {
  // Start first stepper motor
  digitalWrite(enablePin1, LOW); // Enable motor
  digitalWrite(dirPin1, HIGH);   // Set direction
  unsigned long startTime = millis();
  while (millis() - startTime < 10000) {  // 10 seconds duration
    digitalWrite(stepPin1, HIGH);
    delayMicroseconds(12000);
    digitalWrite(stepPin1, LOW);
    delayMicroseconds(12000);
  }
  
  // Stop first stepper motor and start second one
  digitalWrite(enablePin1, HIGH); // Disable motor
  startStepperMotor2();
}

void startStepperMotor2() {
  // Start second stepper motor
  digitalWrite(enablePin2, LOW); // Enable motor
  digitalWrite(dirPin2, HIGH);   // Set direction
  unsigned long startTime = millis();
  while (millis() - startTime < 10000) {  // 10 seconds duration
    digitalWrite(stepPin2, HIGH);
    delayMicroseconds(5000);
    digitalWrite(stepPin2, LOW);
    delayMicroseconds(5000);
  }
  
  // Stop second stepper motor and start relay (third motor)
  digitalWrite(enablePin2, HIGH); // Disable motor
  startRelay();
}

void startRelay() {
  // Start relay (third motor) for 2 minutes
  digitalWrite(relayPin, HIGH);  // Turn on relay
  delay(10000);                 // Wait for 10 seconds (less than 2 minutes)
  digitalWrite(relayPin, LOW);   // Turn off relay
  
  // After turning off relay, turn on DC motor
  startMotorControl();
}

void startMotorControl() {
  // Move motor forward for 90 degrees
  moveMotorForward();
  
  // Calculate time to rotate 90 degrees
  float rpm = 6000; // Motor speed in RPM
  float timeToRotate90 = (60 / rpm) * 90; // Time to rotate 90 degrees (seconds)

  // Wait until the motor completes 90-degree rotation
  delay(timeToRotate90 * 1000); // Convert to milliseconds

  // Stop motor after 90-degree rotation
  stopMotor();

  delay(1000); // Short delay

  // Move motor backward for 90 degrees (to return to the same position)
  moveMotorBackward();
  
  // Wait until motor completes 90-degree rotation in opposite direction
  delay(timeToRotate90 * 1000);

  // Stop motor after returning to the original position
  stopMotor();

  // Ask for chocolate after all motors are done
  askForChocolate();
}

void moveMotorForward() {
  Serial.println("Motor moving forward.");
  digitalWrite(motorIn1Pin, HIGH);
  digitalWrite(motorIn2Pin, LOW);
  analogWrite(motorEnablePin, 150); // Adjust speed (0-255)
}

void moveMotorBackward() {
  Serial.println("Motor moving backward.");
  digitalWrite(motorIn1Pin, LOW);
  digitalWrite(motorIn2Pin, HIGH);
  analogWrite(motorEnablePin, 150); // Adjust speed (0-255)
}

void stopMotor() {
  Serial.println("Motor stopped.");
  digitalWrite(motorIn1Pin, LOW);
  digitalWrite(motorIn2Pin, LOW);
  analogWrite(motorEnablePin, 0); // Stop motor
}

void askForChocolate() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Add Chocolate?");
  lcd.setCursor(0, 1);
  lcd.print("5=Yes, 6=No");
  bool choosingChocolate = true;
  while (choosingChocolate) {
    char key = keypad.getKey();
    if (key == '5') {
      chocolateChoice = true;
      
      // Start motors after pressing 5
      startMotorsIBT2();  // Run motors
      delay(1000);  // Wait a bit before showing the message
      
      // Show chocolate added message
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Chocolate added");
      
      choosingChocolate = false;
    } else if (key == '6') {
      chocolateChoice = false;
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("No chocolate");
      choosingChocolate = false;
    }
  }
}
void runStepperMotor() {
  Serial.println("Stepper Motor Running...");
  digitalWrite(enablePin, LOW);  // تفعيل الـ Stepper Motor
  digitalWrite(dirPin, HIGH);    // تعيين الاتجاه (يمكن تغييره حسب الحاجة)

  // تشغيل الـ Stepper Motor لفترة محددة
  unsigned long startTime = millis();
  while (millis() - startTime < 1000) {  // تشغيل لمدة 5 ثواني
    digitalWrite(stepPin, HIGH);
    delayMicroseconds(stepDelay);
    digitalWrite(stepPin, LOW);
    delayMicroseconds(stepDelay);
  }

  digitalWrite(enablePin, HIGH);  // تعطيل الـ Stepper Motor
  Serial.println("Stepper Motor Stopped.");
}

void startMotorsIBT2() {
  // Start the IBT-2 motors
  analogWrite(R_PWM, 100);
  analogWrite(L_PWM, 0);
  Serial.println("Motors Running...");
}

void startMotors() {
  // Initialize and start the main motors
  Serial.println("Starting Main Motors...");
  
  // Example: Start the DC motor
  moveMotorForward();  // Move the motor forward initially
  delay(1000);         // Run for 1 second
  stopMotor();         // Stop the motor
  
  // You can add more motor initialization code here if needed
}


void stopIBT2Motor() {
  Serial.println("Stopping IBT-2 Motor...");
  analogWrite(R_PWM, 0);  // إيقاف الـ IBT-2 Motor
  analogWrite(L_PWM, 0);
}