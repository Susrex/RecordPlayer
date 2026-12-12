#ifndef BUTTON
#define BUTTON

/* @brief Button class to handle button clicks and releases
 *
 * The button must be connected to a digital pin and GND.
 */

#include "constants.h"
#include <Arduino.h>

constexpr int FILTER_DELAY = 30; // [ms] delay between reading button state
								 // again (to filter invalid clicks)

enum ButtonState {
	BS_CLICKED,
	BS_RELEASED,
};

class Button
{
  public:
	void init(byte pin)
	{
		_pin = pin;
		_lastSignal = 0;
		_state = BS_RELEASED;
		pinMode(_pin, INPUT_PULLUP);
	}

	/**
	 * @brief Returns true if button was released
	 *
	 * @param t Current timestamp
	 * @return true after button was clicked and released
	 */
	bool buttonSignal(timestamp t)
	{
		timestamp delta = t - _lastSignal;

		if(delta < FILTER_DELAY) {
			return false;
		}

		_lastSignal = t;

		if(!digitalRead(_pin)) {
			if(_state == BS_RELEASED) {
				_state = BS_CLICKED;
				return false;
			}
		} else {
			if(_state == BS_CLICKED) {
				_state = BS_RELEASED;
				return true;
			}
		}

		return false;
	}

  private:
	timestamp _lastSignal;
	byte _pin;
	ButtonState _state;
};

#endif // BUTTON
