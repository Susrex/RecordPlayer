#include <Arduino.h>
#include <Servo.h>

typedef unsigned long timestamp;

constexpr byte SERVO_PIN = 9;
constexpr int SERVO_STEP = 1; // [deg]
timestamp servoUpdate = 15;	  // [ms]

enum ServoState { SS_LEFT = -1, SS_RIGHT = 1, SS_IDLE };
enum Direction { LEFT, RIGHT };

class AsyncServo
{
  public:
	void init(byte pin) { _servo.attach(pin); }

	void update(timestamp currentTime)
	{
		if(currentTime - _lastUpdate < servoUpdate || _state == SS_IDLE) {
			return;
		}
		_lastUpdate = currentTime;

		_currentPosition += _state * SERVO_STEP;
		_servo.write(_currentPosition);

		if(_currentPosition == _destination) {
			// TODO: What is step doesn't match destination?
			_state = SS_IDLE;
		}
	}

	void moveTo(int destination, Direction direction)
	{
		_destination = destination;
		_state = (direction == LEFT) ? SS_LEFT : SS_RIGHT;
	}

  private:
	Servo _servo;
	ServoState _state;
	int _destination;
	int _currentPosition;
	timestamp _lastUpdate;
};

AsyncServo asyncServo;

void setup()
{
	Serial.begin(9600);
	asyncServo.init(SERVO_PIN);

	asyncServo.moveTo(90, RIGHT);
}

void loop()
{
	timestamp currentTime = millis();

	asyncServo.update(currentTime);
}
