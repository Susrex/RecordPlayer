#ifndef SPEED_SENSOR_H
#define SPEED_SENSOR_H

// Platter speed from a hall sensor: one magnet under the platter = one pulse per turn.

#include <Arduino.h>

class SpeedSensor
{
  public:
	void init(byte pin, float nominalRpm)
	{
		_nominalRpm = nominalRpm;
		_minPeriodUs = (unsigned long)(60e6 / nominalRpm / 2); // ignore double pulses
		_instance = this;
		pinMode(pin, INPUT_PULLUP);
		attachInterrupt(digitalPinToInterrupt(pin), isr, FALLING);
	}

	// true once per turn, then rpm() and errorPct() hold the new value
	bool newTurn()
	{
		if(!_new) {
			return false;
		}
		noInterrupts();
		unsigned long p = _period;
		_new = false;
		interrupts();
		_periodUs = p;
		_rpm = 60e6 / p;
		return true;
	}

	float rpm() const { return _rpm; }
	unsigned long periodUs() const { return _periodUs; }
	float errorPct() const { return (_rpm - _nominalRpm) / _nominalRpm * 100.0; }

  private:
	static SpeedSensor* _instance;
	float _nominalRpm;
	float _rpm = 0;
	unsigned long _periodUs = 0;
	unsigned long _minPeriodUs;
	volatile unsigned long _last = 0;
	volatile unsigned long _period = 0;
	volatile bool _new = false;

	static void isr()
	{
		SpeedSensor* s = _instance;
		unsigned long now = micros();
		if(now - s->_last < s->_minPeriodUs) {
			return;
		}
		if(s->_last != 0) {
			s->_period = now - s->_last;
			s->_new = true;
		}
		s->_last = now;
	}
};

SpeedSensor* SpeedSensor::_instance = nullptr;

#endif // SPEED_SENSOR_H
