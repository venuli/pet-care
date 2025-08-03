#include <NewPing.h>
#include <Servo.h>
#include <SD.h>
#include <TMRpcm.h>
#include <SPI.h>

#define TRIG_PIN 8 // Trig
#define ECHO_PIN 9 // Echo
#define LEFT_MOTOR_FORWARD 2 // Left forward
#define RIGHT_MOTOR_FORWARD 4 // Right forward
#define LEFT_MOTOR_BACKWARD 5 // Left backward
#define RIGHT_MOTOR_BACKWARD 6 // Right backward
#define ENABLE_A A1 // Enable A
#define ENABLE_B A0 // Enable B
#define SERVO1_PIN 12 // Servo motor 1
#define SERVO2_PIN 13 // Servo motor 2
#define DISTANCE_THRESHOLD 20
#define LASER_PIN 10 // Laser
#define RELAY_PIN 7 // Relay control pin
#define BUZZER_PIN 3 // Buzzer pin
#define SD_CS_PIN A2 // SD pin
#define SPEAKER_PIN 11 // Speaker pin

#define FORWARD 'F'
#define BACKWARD 'B'
#define LEFT 'L'
#define RIGHT 'R'
#define CIRCLE 'C'
#define CROSS 'X'
#define TRIANGLE 'T'
#define SQUARE 'S'
#define START 'A'
#define PAUSE 'P'
#define STOP 'Z' // Changed to 'Z' to avoid duplication

NewPing sonar(TRIG_PIN, ECHO_PIN, 200);
Servo servo1;
Servo servo2;
TMRpcm tmrpcm; // Clibrary object

char currentCommand = STOP; // Default to stopped state
unsigned long lastRandomMove = 0;
unsigned long randomMoveInterval = 120000;
unsigned long lastSensorRead = 0;
unsigned long sensorReadInterval = 500; // Increased interval sensor readings
unsigned long rotationCounter = 0; // Counter for rotations

void setup() {
  pinMode(LEFT_MOTOR_FORWARD, OUTPUT);
  pinMode(RIGHT_MOTOR_FORWARD, OUTPUT);
  pinMode(LEFT_MOTOR_BACKWARD, OUTPUT);
  pinMode(RIGHT_MOTOR_BACKWARD, OUTPUT);
  pinMode(ENABLE_A, OUTPUT);
  pinMode(ENABLE_B, OUTPUT);
  pinMode(LASER_PIN, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  servo1.attach(SERVO1_PIN);
  servo2.attach(SERVO2_PIN);

  // Move default servos positions
  servo1.write(20); // Horizontal position
  servo2.write(20); // Vertical position

  analogWrite(ENABLE_A, 128); // Set motor speed to 50%
  analogWrite(ENABLE_B, 128); 
  Serial.begin(9600);

  randomSeed(analogRead(0));//different sequences of random numbers each time the program runs

  digitalWrite(RELAY_PIN, HIGH); // Keep relay on as long as power is on

  if (!SD.begin(SD_CS_PIN)) {
    Serial.println("SD initialization failed!");
    return;
  }

  tmrpcm.speakerPin = SPEAKER_PIN; // Define the speaker pin
  tmrpcm.setVolume(5); // Set volume level (0 to 7)
}

void loop() {
  unsigned long currentTime = millis(); //arduino board on time
  if (currentTime - lastSensorRead >= sensorReadInterval) {
    lastSensorRead = currentTime;
    followUltrasonicSensor();
  }
  delay(100); // Add a more significant delay to slow down the overall response

  // Check for Bluetooth commands
  if (Serial.available()) {
    currentCommand = Serial.read();
    executeCommand(currentCommand);
  }
}

void followUltrasonicSensor() {
  int distance = sonar.ping_cm();
  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  if (distance > 0 && distance < DISTANCE_THRESHOLD) {
    stopMotors();
    rotationCounter++;//increment the rotation counter
    delay(500); // Increased delay between turns
    if (random(2) == 0) {
      turnLeft();
    } else {
      turnRight();
    }
    delay(500); // Increased delay between turns
  } else {
    moveForward();
    rotationCounter = 0; // Reset counter when moving forward
  }

  // Check if the rotation counter has reached 2
  if (rotationCounter >= 2) {
    moveBackward();
    delay(2000); // Move backward for 2 seconds
    rotationCounter = 0; // Reset the counter
  }
}

void executeCommand(char command) {
  switch (command) {
    case FORWARD:
      moveForward();
      break;
    case BACKWARD:
      moveBackward();
      break;
    case LEFT:
      turnLeft();
      break;
    case RIGHT:
      turnRight();
      break;
    case CIRCLE:
      // Rotate servos continuously between 20 and 30 degrees
      while (Serial.available() == 0) { // Loop until a new command is received
        servo1.write(180);
        delay(100);
        servo1.write(140);
        delay(100);

        servo2.write(180);
        delay(200);
        servo2.write(145);
        delay(250);
      }
      break;
    case CROSS:
      stopMotors();
      break;
    case TRIANGLE:
      digitalWrite(LASER_PIN, !digitalRead(LASER_PIN)); // Toggle laser state
      break;
    case SQUARE:
      digitalWrite(BUZZER_PIN, HIGH); // Activate buzzer
      delay(1000); // Keep the buzzer on for 1 second
      digitalWrite(BUZZER_PIN, LOW); // Deactivate buzzer
      break;
    case START:
      digitalWrite(RELAY_PIN, HIGH); // Activate relay
      break;
    case PAUSE:
      digitalWrite(RELAY_PIN, LOW); // Deactivate relay
      break;
    case STOP:
      stopMotors();
      break;
    default:
      stopMotors(); // Stop the motors if an invalid or no command is received
      Serial.println("Invalid or no command received");
      break;
  }
}

void moveForward() {
  analogWrite(ENABLE_A, 128); // 50% speed for both motors
  analogWrite(ENABLE_B, 128); 
  digitalWrite(LEFT_MOTOR_FORWARD, HIGH);
  digitalWrite(RIGHT_MOTOR_FORWARD, HIGH);
  digitalWrite(LEFT_MOTOR_BACKWARD, LOW);
  digitalWrite(RIGHT_MOTOR_BACKWARD, LOW);
  delay(200); // Delay to slow down the forward movement
}

void moveBackward() {
  analogWrite(ENABLE_A, 128); // 50% speed for both motors
  analogWrite(ENABLE_B, 128); 
  digitalWrite(LEFT_MOTOR_FORWARD, LOW);
  digitalWrite(RIGHT_MOTOR_FORWARD, LOW);
  digitalWrite(LEFT_MOTOR_BACKWARD, HIGH);
  digitalWrite(RIGHT_MOTOR_BACKWARD, HIGH);
}

void stopMotors() {
  digitalWrite(LEFT_MOTOR_FORWARD, LOW);
  digitalWrite(RIGHT_MOTOR_FORWARD, LOW);
  digitalWrite(LEFT_MOTOR_BACKWARD, LOW);
  digitalWrite(RIGHT_MOTOR_BACKWARD, LOW);
}

void turnLeft() {
  analogWrite(ENABLE_A, 128); // 50% speed for both motors
  analogWrite(ENABLE_B, 128); 
  digitalWrite(LEFT_MOTOR_FORWARD, LOW);
  digitalWrite(RIGHT_MOTOR_FORWARD, HIGH);
  digitalWrite(LEFT_MOTOR_BACKWARD, HIGH);
  digitalWrite(RIGHT_MOTOR_BACKWARD, LOW);
  delay(200); 
}

void turnRight() {
  analogWrite(ENABLE_A, 128); // 50% speed for both motors
  analogWrite(ENABLE_B, 128); 
  digitalWrite(LEFT_MOTOR_FORWARD, HIGH);
  digitalWrite(RIGHT_MOTOR_FORWARD, LOW);
  digitalWrite(LEFT_MOTOR_BACKWARD, LOW);
  digitalWrite(RIGHT_MOTOR_BACKWARD, HIGH);
  delay(200); 
}