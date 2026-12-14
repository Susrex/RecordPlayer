/**
 * @file
 * @brief Hall sensor interface
 *
 * Uses a simple confidence counter to filter out noise and debounce the
 * signal. Every HALL_SAMPLE_INTERVAL ms, the sensor is sampled. If the magnet
 * is present, the confidence counter is incremented, otherwise it is
 * decremented. Upon reaching HALL_CONFIDENCE_MAX, the magnet is considered
 * present. Upon reaching HALL_CONFIDENCE_MIN, the magnet is considered absent.
 * The confidence counter is clamped between HALL_CONFIDENCE_MIN and
 * HALL_CONFIDENCE_MAX.
 *
 */

#ifndef HALL_SENSOR_H
#define HALL_SENSOR_H

#include "constants.h"
#include <Arduino.h>

constexpr timestamp HALL_SAMPLE_INTERVAL = 10; // [ms]
constexpr int8_t HALL_CONFIDENCE_MAX = 100;	   // 8 * 10 ms = 80 ms to confirm
constexpr int8_t HALL_CONFIDENCE_MIN = 0;	   // 8 * 10 ms = 80 ms to confirm

class HallSensor
{
  public:
	/**
	 * @brief Initialize the hall sensor
	 * @param pin Digital pin connected to the hall sensor
	 * @param activeLevel LOW for standard open-drain sensors, HIGH if
	 * active-high
	 */
	void init(byte pin, byte activeLevel = LOW)
	{
		_pin = pin;
		_activeLevel = activeLevel;
		pinMode(_pin, _activeLevel == LOW ? INPUT_PULLUP : INPUT);

		_present = magnetPresent();
		_confidence = _present ? HALL_CONFIDENCE_MAX : 0;
		_lastSampleTime = 0;
	}

	/**
	 * @brief Sample the hall sensor and update the confidence counter.
	 *
	 * Must be called at least every HALL_SAMPLE_INTERVAL ms. Returns true if
	 * the magnet was detected entering the sensor (confidence reached
	 * HALL_CONFIDENCE_MAX).
	 *
	 * @param currentTime Current time in milliseconds
	 * @return
	 */
	bool magnetEnterSignal(timestamp currentTime)
	{
		if(currentTime - _lastSampleTime < HALL_SAMPLE_INTERVAL) {
			return false;
		}
		_lastSampleTime = currentTime;

		_confidence = magnetPresent() ? _confidence + 1 : _confidence - 1;
		_confidence
			= constrain(_confidence, HALL_CONFIDENCE_MIN, HALL_CONFIDENCE_MAX);
		Serial.println(_confidence);

		switch(_confidence) {
		case HALL_CONFIDENCE_MAX:
			if(!_present) {
				_present = true;
				return true;
			}
			break;
		case HALL_CONFIDENCE_MIN:
			_present = false;
			break;
		}
		return false;
	}

	bool isMagnetPresent() const { return _present; }

  private:
	timestamp _lastSampleTime = 0;
	byte _pin = 255;
	byte _activeLevel = LOW;
	int8_t _confidence = 0;
	bool _present = false;

	bool magnetPresent() const { return digitalRead(_pin) == _activeLevel; }
};

#endif // HALL_SENSOR_H
