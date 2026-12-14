/**
 * @file
 * @brief Analog Hall sensor interface
 *
 * Uses a confidence counter to filter out noise and debounce the analog
 * signal. Every HALL_SAMPLE_INTERVAL ms, the sensor is sampled. If the analog
 * reading exceeds the threshold, the confidence counter is incremented;
 * otherwise it is decremented.
 */

#ifndef HALL_SENSOR_H
#define HALL_SENSOR_H

#include "HardwareSerial.h"
#include "constants.h"
#include <Arduino.h>

constexpr timestamp HALL_SAMPLE_INTERVAL = 10; // [ms]
constexpr int8_t HALL_CONFIDENCE_MAX = 10; // 10 * 10 ms = 100 ms to confirm
constexpr int8_t HALL_CONFIDENCE_MIN = 0;
constexpr int HALL_THRESHOLD = 510; // 0-1023 ADC (~512 is resting mid-point)

class HallSensor
{
  public:
	/**
	 * @brief Initialize the analog hall sensor
	 * @param pin Analog pin connected to the sensor's A0 output (e.g., A0)
	 * @param threshold ADC value above which the magnet is considered present
	 */
	void init(byte pin, int threshold = HALL_THRESHOLD)
	{
		_pin = pin;
		_threshold = threshold;
		pinMode(_pin, INPUT);

		_present = magnetPresent();
		_confidence = _present ? HALL_CONFIDENCE_MAX : HALL_CONFIDENCE_MIN;
		_lastSampleTime = 0;
	}

	/**
	 * @brief Sample the hall sensor and update the confidence counter.
	 * @param currentTime Current time in milliseconds
	 * @return true once when the magnet enters detection range
	 */
	bool magnetEnterSignal(timestamp currentTime)
	{
		if(currentTime - _lastSampleTime < HALL_SAMPLE_INTERVAL) {
			return false;
		}
		_lastSampleTime = currentTime;

		int next = _confidence + (magnetPresent() ? 1 : -1);
		_confidence
			= constrain(next, HALL_CONFIDENCE_MIN, HALL_CONFIDENCE_MAX);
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
	int readRaw() const { return analogRead(_pin); }

  private:
	timestamp _lastSampleTime = 0;
	byte _pin = A0;
	int _threshold = HALL_THRESHOLD;
	int8_t _confidence = 0;
	bool _present = false;

	bool magnetPresent() const
	{
		int raw = analogRead(_pin);
		Serial.println(raw);
		return raw < _threshold;
	}
};

#endif // HALL_SENSOR_H
