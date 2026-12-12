#include "AsyncServo.cpp"
#include "HallSensor.cpp"
#include "Stepper.cpp"
#include "button.cpp"
#include "constants.h"
#include <Arduino.h>
#include <Servo.h>

// Pins
constexpr byte SERVO_PIN = 8;
constexpr byte BUTTON_TURN_RIGHT_PIN = 11;
constexpr byte BUTTON_TURN_LEFT_PIN = 12;
constexpr byte BUTTON_LIFT_PIN = 10;
constexpr byte STEPPER_STEP_PIN = 6;
constexpr byte STEPPER_DIR_PIN = 7;
constexpr byte HALL_SENSOR_PIN = 9;

// Components
AsyncServo servo;
Stepper stepper;
Button buttonLift;
Button buttonTurnLeft;
Button buttonTurnRight;
HallSensor hallSensor;

enum PlayerState {
	PLAYER_IDLE,
	PLAYER_PLACING_NEEDLE,
	PLAYER_PLAYING,
	PLAYER_REMOVING_NEEDLE,
};

void setup()
{
	Serial.begin(9600);

	servo.init(SERVO_PIN);
	servo.set_speed(20);
	buttonLift.init(BUTTON_LIFT_PIN);
	buttonTurnRight.init(BUTTON_TURN_RIGHT_PIN);
	buttonTurnLeft.init(BUTTON_TURN_LEFT_PIN);
	stepper.init(STEPPER_STEP_PIN, STEPPER_DIR_PIN);
	stepper.set_speed(10);
	hallSensor.init(HALL_SENSOR_PIN, HIGH);
}

PlayerState playerState = PLAYER_IDLE;

void player_update(timestamp currentTime) {}

void loop()
{
	timestamp currentTime = millis();

	const int angle = 50;

	bool lift = buttonLift.buttonSignal(currentTime);
	bool turnLeft = buttonTurnLeft.buttonSignal(currentTime);
	bool turnRight = buttonTurnRight.buttonSignal(currentTime);
	bool magnet = hallSensor.magnetEnterSignal(currentTime);

	if(turnRight) {
		Serial.println("Lift");
		stepper.turn_by(angle, STEPPER_CLOCKWISE);
	}

	if(turnLeft) {
		Serial.println("Turn");
		stepper.turn_by(angle, STEPPER_COUNTER_CLOCKWISE);
	}

	if(lift) {
		Serial.println("Lift");
		servo.toggle();
	}

	if(magnet) {
		Serial.println("Magnet");
	}

	stepper.update(micros());
	servo.update(currentTime);
}
