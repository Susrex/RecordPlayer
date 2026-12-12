#ifndef HALL_SENSOR
#define HALL_SENSOR

#include "constants.h"
#include <Arduino.h>

constexpr timestamp HALL_FILTER_DELAY = 30; // [ms]

enum HallSensorState {
	HS_MAGNET_ABSENT,
	HS_MAGNET_ENTERING,
	HS_MAGNET_PRESENT,
	HS_MAGNET_LEAVING,
};

class HallSensor
{
  public:
	/**
	 * @brief Initialize the hall sensor
	 *
	 * @param digital pin connected to the hall sensor
	 * @param activeLevel
	 */
	void init(byte pin, byte activeLevel = LOW)
	{
		_pin = pin;
		_activeLevel = activeLevel;
		pinMode(_pin, _activeLevel == LOW ? INPUT_PULLUP : INPUT);
		_state = magnetPresent() ? HS_MAGNET_PRESENT : HS_MAGNET_ABSENT;
		_stateSince = 0;
	}

	bool magnetEnterSignal(timestamp currentTime)
	{
		bool currentMagnet = magnetPresent();

		switch(_state) {
		case HS_MAGNET_ABSENT:
			if(currentMagnet) {
				_state = HS_MAGNET_ENTERING;
				_stateSince = currentTime;
			}
			break;
		case HS_MAGNET_ENTERING:
			if(!currentMagnet) {
				_state = HS_MAGNET_ABSENT;
			} else if(currentTime - _stateSince >= HALL_FILTER_DELAY) {
				_state = HS_MAGNET_PRESENT;
				return true;
			}
			break;
		case HS_MAGNET_PRESENT:
			if(!currentMagnet) {
				_state = HS_MAGNET_LEAVING;
				_stateSince = currentTime;
			}
			break;
		case HS_MAGNET_LEAVING:
			if(currentMagnet) {
				_state = HS_MAGNET_PRESENT;
			} else if(currentTime - _stateSince >= HALL_FILTER_DELAY) {
				_state = HS_MAGNET_ABSENT;
			}
			break;
		}

		return false;
	}

  private:
	timestamp _stateSince;
	byte _pin;
	byte _activeLevel;
	HallSensorState _state;

	bool magnetPresent() { return digitalRead(_pin) == _activeLevel; }
};

#endif // HALL_SENSOR
