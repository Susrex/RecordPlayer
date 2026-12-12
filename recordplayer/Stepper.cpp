#ifndef STEPPER
#define STEPPER

#include "constants.h"
#include <Arduino.h>

constexpr int STEPS_PER_REVOLUTION = 200;

enum StepperState {
	STEPPER_OFF,
	STEPPER_PULSE_HIGH,
	STEPPER_PULSE_LOW,
};

struct TurningTo {
	bool isTurning;
	int stepsLeft;
};

class Stepper
{
  public:
	/**
	 * @brief Initialize the stepper motor
	 *
	 * @param stepPin
	 * @param dirPin
	 * @param edgeIntervalUs time between STEP pin transitions in microseconds,
	 * controls speed
	 */
	void init(byte stepPin, byte dirPin,
			  timestamp edgeIntervalUs = STEPPER_EDGE_INTERVAL_US)
	{
		_stepPin = stepPin;
		_dirPin = dirPin;
		_state = STEPPER_OFF;
		_lastTransition = 0;
		_edgeIntervalUs = edgeIntervalUs;
		_turningTo.isTurning = false;
		_turningTo.stepsLeft = 0;
		pinMode(_stepPin, OUTPUT);
		pinMode(_dirPin, OUTPUT);
		digitalWrite(_stepPin, LOW);
	}

	void update(timestamp currentTime)
	{
		if(_state == STEPPER_OFF
		   || currentTime - _lastTransition < _edgeIntervalUs) {
			return;
		}
		_lastTransition = currentTime;

		switch(_state) {
		case STEPPER_OFF:
			break;
		case STEPPER_PULSE_HIGH:
			set_low();
			if(_turningTo.isTurning && _turningTo.stepsLeft == 0) {
				_turningTo.isTurning = false;
				stop();
			}
			break;
		case STEPPER_PULSE_LOW:
			if(_turningTo.isTurning) {
				if(_turningTo.stepsLeft <= 0) {
					_turningTo.isTurning = false;
					stop();
					return;
				}
				_turningTo.stepsLeft--;
			}
			set_high();
			break;
		}
	}

	void turn(StepperDirection direction)
	{
		set_direction(direction);
		set_high();
		_lastTransition = micros();
	}

	void stop()
	{
		digitalWrite(_stepPin, LOW);
		_state = STEPPER_OFF;
	}

	void set_speed(unsigned int rpm)
	{
		if(rpm == 0) {
			stop();
			return;
		}

		constexpr unsigned long MICROSECONDS_PER_MINUTE = 60UL * 1000000UL;
		const unsigned long stepPeriodUs
			= MICROSECONDS_PER_MINUTE
			  / (static_cast<unsigned long>(rpm) * STEPS_PER_REVOLUTION);

		_edgeIntervalUs = stepPeriodUs / 2;
	}

	// Blocking call to turn the stepper a number of steps in a given direction
	void turn(int steps, StepperDirection direction)
	{
		digitalWrite(_dirPin, (direction == LEFT) ? LOW : HIGH);

		for(int i = 0; i < steps; i++) {
			digitalWrite(_stepPin, HIGH);
			delayMicroseconds(STEPPER_EDGE_INTERVAL_US);
			digitalWrite(_stepPin, LOW);
			delayMicroseconds(STEPPER_EDGE_INTERVAL_US);
		}
	}
	bool is_turning() const { return _turningTo.isTurning; }

	void turn_by(int angle, StepperDirection direction)
	{
		const int steps
			= (static_cast<long>(angle) * STEPS_PER_REVOLUTION) / 360;
		set_direction(direction);
		_turningTo.isTurning = true;
		_turningTo.stepsLeft = steps;
		_lastTransition = 0;
		_state = STEPPER_PULSE_LOW;
	}

  private:
	byte _stepPin;
	byte _dirPin;
	timestamp _edgeIntervalUs;
	timestamp _lastTransition;
	StepperState _state;
	TurningTo _turningTo;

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
