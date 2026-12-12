#ifndef ASYNC_SERVO
#define ASYNC_SERVO

#include "constants.h"
#include <Arduino.h>
#include <Servo.h>

constexpr timestamp SERVO_UPDATE = 15; // [ms]
constexpr int SERVO_STEP = 1;		   // [deg]
constexpr timestamp SERVO_MILLISECONDS_PER_SECOND = 1000;
constexpr timestamp SERVO_MAX_SPEED_DEGREES_PER_SECOND
	= SERVO_MILLISECONDS_PER_SECOND * SERVO_STEP;

constexpr int SERVO_UP_POSITION = 40;
constexpr int SERVO_DOWN_POSITION = 180;

enum ServoState { SS_LEFT = -1, SS_RIGHT = 1, SS_IDLE = 0 };

class AsyncServo
{
  public:
	void init(byte pin, timestamp updateInterval = SERVO_UPDATE)
	{
		_updateInterval = updateInterval;
		_state = SS_IDLE;
		_destination = 0;
		_lastUpdate = 0;
		_movingUp = false;
		// Servo attach drives the servo to position 90
		_currentPosition = 90;
		_servo.attach(pin);
	}

	void update(timestamp currentTime)
	{
		if(currentTime - _lastUpdate < _updateInterval || _state == SS_IDLE) {
			return;
		}
		_lastUpdate = currentTime;

		int nextPosition = _currentPosition + _state * SERVO_STEP;
		if((_state == SS_LEFT && nextPosition <= _destination)
		   || (_state == SS_RIGHT && nextPosition >= _destination)) {
			nextPosition = _destination;
			_state = SS_IDLE;
		}

		_currentPosition = nextPosition;
		_servo.write(_currentPosition);
	}

	void moveTo(int destination)
	{
		_destination = constrain(destination, 0, 180);

		if(_destination == _currentPosition) {
			_state = SS_IDLE;
		} else {
			_state = (_destination < _currentPosition) ? SS_LEFT : SS_RIGHT;
		}
	}

	void up()
	{
		_movingUp = true;
		moveTo(SERVO_UP_POSITION);
	}

	void down()
	{
		_movingUp = false;
		moveTo(SERVO_DOWN_POSITION);
	}

	bool is_moving() const { return _state != SS_IDLE; }

	bool set_speed(unsigned int degreesPerSecond)
	{
		_updateInterval = (SERVO_MILLISECONDS_PER_SECOND * SERVO_STEP
						   + degreesPerSecond - 1)
						  / degreesPerSecond;
		return true;
	}

	void toggle()
	{
		if(_movingUp) {
			down();
		} else {
			up();
		}
	}

  private:
	Servo _servo;
	ServoState _state;
	int _destination;
	int _currentPosition;
	timestamp _updateInterval;
	timestamp _lastUpdate;
	bool _movingUp;
};

#endif // ASYNC_SERVO
