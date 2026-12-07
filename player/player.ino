#include "HallSensor.cpp"
#include "Stepper.cpp"
#include "button.cpp"
#include "constants.h"
#include <Arduino.h>
#include <Servo.h>

// Pins
constexpr byte SERVO_PIN = 9;
constexpr byte BUTTON_LIFT_PIN = 2;
constexpr byte BUTTON_TURN_PIN = 3;
constexpr byte STEPPER_STEP_PIN = 10;
constexpr byte STEPPER_DIR_PIN = 11;
constexpr byte HALL_SENSOR_PIN = 4;

// Components
Servo servo;
Stepper stepper;
Button buttonLift;
Button buttonTurn;
HallSensor hallSensor;

void setup()
{
	Serial.begin(9600);
	servo.attach(SERVO_PIN);
	// asyncServo.init(SERVO_PIN);
	buttonLift.init(BUTTON_LIFT_PIN);
	buttonTurn.init(BUTTON_TURN_PIN);
	stepper.init(STEPPER_STEP_PIN, STEPPER_DIR_PIN);
	stepper.set_speed(10);
	hallSensor.init(HALL_SENSOR_PIN, HIGH);
}

void loop()
{
	timestamp currentTime = millis();

	bool lift = buttonLift.buttonSignal(currentTime);
	bool turn = buttonTurn.buttonSignal(currentTime);
	bool magnet = hallSensor.magnetEnterSignal(currentTime);

	if(lift) {
		Serial.println("Lift");
		stepper.turn(STEPPER_CLOCKWISE);
		servo.write(180);
	}

	if(turn) {
		Serial.println("Turn");
		stepper.turn(STEPPER_COUNTER_CLOCKWISE);
		servo.write(0);
	}

	if(magnet) {
		Serial.println("Magnet");
	}

	stepper.update(micros());
}
