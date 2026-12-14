#include "AsyncServo.cpp"
#include "HallSensor.cpp"
#include "Platter.h"
#include "SpeedSensor.h"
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
constexpr byte HALL_SENSOR_PIN = A0;
constexpr byte BUTTON_PLATTER_PIN = 3;
constexpr byte PLATTER_STEP_PIN = 4;
constexpr byte PLATTER_EN_PIN = 5;
constexpr byte PLATTER_DIR_PIN = 13; // also the on-board LED
constexpr byte SPEED_HALL_PIN = 2;	 // speed hall sensor, interrupt pin

// Config
/**
 * @brief How many degrees to turn when placing the needle on the vinyl from
 * home
 */
constexpr int DEG_VINIL = 18;

/**
 * @brief How many degrees to turn when homing
 *
 * There is no sensor to detect the position... Using fixed angle instead.
 */
constexpr int DEG_HOME = 45;
constexpr int HALL_SENSOR_THRESHOLD = 511;

enum PlayerState {
	PLAYER_IDLE,
	// Place sequence
	PLAYER_PLACE_HOME_CCW,
	PLAYER_PLACE_MOVE_TO_VINYL_CW,
	PLAYER_PLACE_LOWER_NEEDLE,
	PLAYER_PLACE_RETURN_CCW,
	// Playing
	PLAYER_PLAYING,
	// Remove sequence
	PLAYER_REMOVE_HOME_CCW,
	PLAYER_REMOVE_SEEK_MAGNET_CW,
	PLAYER_REMOVE_LIFT_NEEDLE,
	PLAYER_REMOVE_RETURN_CCW,
};

// Components
AsyncServo servo;
Stepper stepper;
Button buttonLift;
Button buttonTurnLeft;
Button buttonTurnRight;
HallSensor hallSensor;
Button buttonPlatter;
Platter platter;
SpeedSensor speedSensor;
PlayerState playerState;

/**
 * @brief Blocking call to home the player (servo up, stepper to home position)
 */
void player_home()
{
	Serial.println("Homing...");
	servo.up();
	while(servo.is_moving()) {
		servo.update(millis());
	}

	stepper.turn_by(DEG_HOME, STEPPER_COUNTER_CLOCKWISE);
	while(stepper.is_turning()) {
		stepper.update(micros());
	}
	Serial.println("State: Idle");
}

void setup()
{
	Serial.begin(9600);

	// Before player_home(): EN goes HIGH, so the platter driver is off
	platter.init(PLATTER_STEP_PIN, PLATTER_DIR_PIN, PLATTER_EN_PIN);
	buttonPlatter.init(BUTTON_PLATTER_PIN);

	servo.init(SERVO_PIN);
	servo.set_speed(20);

	buttonLift.init(BUTTON_LIFT_PIN);
	buttonTurnRight.init(BUTTON_TURN_RIGHT_PIN);
	buttonTurnLeft.init(BUTTON_TURN_LEFT_PIN);

	stepper.init(STEPPER_STEP_PIN, STEPPER_DIR_PIN);
	stepper.set_speed(3);

	hallSensor.init(HALL_SENSOR_PIN, HALL_SENSOR_THRESHOLD);
	speedSensor.init(SPEED_HALL_PIN, PLATTER_RPM);

	playerState = PLAYER_IDLE;
	player_home();
}

void player_start_place()
{
	if(playerState != PLAYER_IDLE) {
		return;
	}
	Serial.println("Action: Place");
	stepper.turn_by(DEG_VINIL, STEPPER_CLOCKWISE);
	playerState = PLAYER_PLACE_MOVE_TO_VINYL_CW;
}

void player_start_remove()
{
	if(playerState != PLAYER_PLAYING && playerState != PLAYER_IDLE) {
		return;
	}
	Serial.println("Action: Remove");
	stepper.turn(STEPPER_CLOCKWISE);
	playerState = PLAYER_REMOVE_SEEK_MAGNET_CW;
}

void player_update(timestamp currentTime, bool magnetDetected)
{
	stepper.update(micros());
	servo.update(currentTime);

	switch(playerState) {
	case PLAYER_IDLE:
	case PLAYER_PLAYING:
		break;

	// --- 1. PLACE SEQUENCE ---
	case PLAYER_PLACE_MOVE_TO_VINYL_CW:
		if(!stepper.is_turning()) {
			servo.down();
			playerState = PLAYER_PLACE_LOWER_NEEDLE;
		}
		break;

	case PLAYER_PLACE_LOWER_NEEDLE:
		if(!servo.is_moving()) {
			stepper.turn_by(DEG_VINIL, STEPPER_COUNTER_CLOCKWISE);
			playerState = PLAYER_PLACE_RETURN_CCW;
		}
		break;

	case PLAYER_PLACE_RETURN_CCW:
		if(!stepper.is_turning()) {
			playerState = PLAYER_PLAYING;
			Serial.println("State: Playing");
		}
		break;

	// --- 2. REMOVE SEQUENCE ---
	case PLAYER_REMOVE_SEEK_MAGNET_CW:
		if(magnetDetected) {
			stepper.stop();
			servo.up();
			playerState = PLAYER_REMOVE_LIFT_NEEDLE;
		}
		break;

	case PLAYER_REMOVE_LIFT_NEEDLE:
		if(!servo.is_moving()) {
			stepper.turn_by(DEG_HOME, STEPPER_COUNTER_CLOCKWISE);
			playerState = PLAYER_REMOVE_RETURN_CCW;
		}
		break;

	case PLAYER_REMOVE_RETURN_CCW:
		if(!stepper.is_turning()) {
			playerState = PLAYER_IDLE;
			Serial.println("State: Idle");
		}
		break;
	}
}

void loop()
{
	timestamp currentTime = millis();

	bool magnetDetected = hallSensor.magnetEnterSignal(currentTime);

	// bool lift = buttonLift.buttonSignal(currentTime);
	bool turnLeft = buttonTurnLeft.buttonSignal(currentTime);
	bool turnRight = buttonTurnRight.buttonSignal(currentTime);
	bool platterToggle = buttonPlatter.buttonSignal(currentTime);

	bool magnet = hallSensor.isMagnetPresent();

	if(turnRight) {
		player_start_place();
	}

	if(turnLeft) {
		player_start_remove();
	}

	if(magnetDetected) {
		Serial.println("Magnet");
	}

	if(platterToggle) {
		platter.toggle();
	}

	player_update(currentTime, magnet);
	platter.update(micros());

	if(speedSensor.newTurn() && platter.is_running()) {
		Serial.print("Platter rpm: ");
		Serial.println(speedSensor.rpm(), 3);
		if(fabs(speedSensor.errorPct()) < 5.0) {
			const float f = 1.0 + 0.5 * speedSensor.errorPct() / 100.0;
			noInterrupts();
			platterPeriodQ16 = (uint32_t)(platterPeriodQ16 * f);
			interrupts();
		}
	}
}
