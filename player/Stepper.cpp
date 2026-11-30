#ifndef STEPPER
#define STEPPER

#include "constants.h"
#include <Arduino.h>

constexpr int STEP_DELAY = 2; // [ms] delay between steps

enum StepperState {
	STEPPER_OFF,
	STEPPER_PULSE_HIGH,
	STEPPER_PULSE_LOW,
};

class Stepper
{
  public:
	void init(byte stepPin, byte dirPin)
	{
		_stepPin = stepPin;
		_dirPin = dirPin;
		_state = STEPPER_OFF;
		_lastStep = 0;
		pinMode(_stepPin, OUTPUT);
		pinMode(_dirPin, OUTPUT);
	}

	void update(timestamp currentTime)
	{
		if(currentTime - _lastStep < STEP_DELAY) {
			return;
		}
		_lastStep = currentTime;

		switch(_state) {
		case STEPPER_OFF:
			break;
		case STEPPER_PULSE_HIGH:
			set_low();
			break;
		case STEPPER_PULSE_LOW:
			set_high();
			break;
		}
	}

	void turn(StepperDirection direction)
	{
		set_direction(direction);
		set_high();
	}

	void stop() { _state = STEPPER_OFF; }

	// Blocking call to turn the stepper a number of steps in a given direction
	void turn(int steps, ServoDirection direction)
	{
		digitalWrite(_dirPin, (direction == LEFT) ? LOW : HIGH);

		for(int i = 0; i < steps; i++) {
			digitalWrite(_stepPin, HIGH);
			delayMicroseconds(STEP_DELAY);
			digitalWrite(_stepPin, LOW);
			delayMicroseconds(STEP_DELAY);
		}
	}

  private:
	byte _stepPin;
	byte _dirPin;
	timestamp _lastStep;
	StepperState _state;

	void set_direction(StepperDirection dir) { digitalWrite(_dirPin, dir); }
	void set_high()
	{
		digitalWrite(_stepPin, HIGH);
		_state = STEPPER_PULSE_HIGH;
	}
	void set_low()
	{
		digitalWrite(_stepPin, LOW);
		_state = STEPPER_PULSE_LOW;
	}
};

#endif // STEPPER
