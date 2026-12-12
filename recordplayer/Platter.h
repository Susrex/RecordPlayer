#ifndef PLATTER_H
#define PLATTER_H

/* @brief Platter stepper (NEMA 17 on an A4988, belt to the platter)
 *
 * Based on stepper-motor.ino. One button starts / stops the platter, the speed
 * ramps up and down with an S-curve so the belt does not slip, and the driver
 * is off (EN = HIGH) while the platter is stopped: no hum, no heat.
 *
 * Timer2 sets the step period. The Servo library needs Timer1, so the
 * platter cannot use it. The STEP pin is not a Timer2 output, so the
 * interrupt writes each pulse itself. Other interrupts can delay one pulse by
 * a few us, but the timer keeps counting, so the average rate stays exact.
 *
 * Do not use tone() or analogWrite() on pins 3 and 11: they also use Timer2.
 *
 * This is a .h, not a .cpp like the other parts: Arduino also compiles each
 * .cpp on its own, and the ISR and its variables would then be defined twice.
 */

#include "constants.h"
#include <Arduino.h>

// Settings
constexpr float PLATTER_RPM = 33.3333;	   // 33.3333 or 45.0
constexpr float PLATTER_PULLEY_D_MM = 40.0; // belt centre line at the motor pulley
constexpr float PLATTER_D_MM = 295.0;	   // belt centre line at the platter
										   // (groove bottom 295 -> centre line 298)
constexpr float PLATTER_SPEED_TRIM_PCT = 0.00; // fine trim after a speed test
constexpr int PLATTER_MOTOR_STEPS = 200;	   // 1.8 deg motor
constexpr int PLATTER_MICROSTEPS = 16; // must match MS1/MS2/MS3 (all HIGH = 16)
constexpr float PLATTER_RAMP_UP_S = 2.0;
constexpr float PLATTER_RAMP_DOWN_S = 2.0;
constexpr bool PLATTER_REVERSE_DIR = true; // true = platter turns the other way

// Internal values
constexpr float PLATTER_TIMER_HZ = 2000000.0; // Timer2 with prescaler 8: 0.5 us per tick
constexpr float PLATTER_MIN_HZ = 300.0;		  // start / stop step rate
constexpr float PLATTER_MAX_HZ = 30000.0; // above this a period is shorter than
										  // PLATTER_MIN_CHUNK
constexpr uint16_t PLATTER_MAX_CHUNK = 256; // Timer2 is 8 bit
constexpr uint16_t PLATTER_MIN_CHUNK = 64;	// 32 us: time for the ISR to load
											// OCR2A before the counter passes it
constexpr timestamp PLATTER_RAMP_TICK_US = 2000;
constexpr timestamp PLATTER_EN_SETTLE_MS = 100;

// Shared with the interrupt
volatile uint32_t platterPeriodQ16 = 0; // step period [ticks], 16.16 fixed point
volatile uint8_t* platterStepPort;
uint8_t platterStepMask;
uint16_t platterTicksLeft = 0; // ticks to the next step, only used by the ISR

/**
 * @brief Runs at the end of each chunk. Makes a STEP pulse when the period is
 * over and loads the next chunk.
 *
 * A period longer than 256 ticks is split into chunks. The last chunk is kept
 * >= PLATTER_MIN_CHUNK. The fractional part of the period is added up in acc,
 * so the average step rate is exact.
 */
ISR(TIMER2_COMPA_vect)
{
	static uint16_t acc = 0;

	if(platterTicksLeft == 0) {
		*platterStepPort |= platterStepMask;
		uint32_t p = platterPeriodQ16;
		uint16_t whole = (uint16_t)(p >> 16);
		uint16_t before = acc;
		acc += (uint16_t)p;
		if(acc < before) {
			whole++; // carry: this period is 1 tick longer
		}
		platterTicksLeft = whole;
		delayMicroseconds(2); // A4988 needs >= 1 us STEP high
		*platterStepPort &= ~platterStepMask;
	}

	uint16_t chunk = platterTicksLeft;
	if(chunk > PLATTER_MAX_CHUNK) {
		chunk = (chunk >= PLATTER_MAX_CHUNK + PLATTER_MIN_CHUNK)
					? PLATTER_MAX_CHUNK
					: chunk - PLATTER_MIN_CHUNK;
	}
	platterTicksLeft -= chunk;
	OCR2A = chunk - 1;
}

enum PlatterState {
	PLATTER_STOPPED,
	PLATTER_RAMP_UP,
	PLATTER_RUNNING,
	PLATTER_RAMP_DOWN,
};

class Platter
{
  public:
	/**
	 * @brief Initialize the platter stepper, driver off
	 *
	 * @return false if the step rate is out of range (check
	 * PLATTER_MICROSTEPS); the platter will then not start
	 */
	bool init(byte stepPin, byte dirPin, byte enPin)
	{
		_enPin = enPin;
		_state = PLATTER_STOPPED;
		_rampPos = 0;
		_lastRampUs = 0;

		digitalWrite(_enPin, HIGH); // HIGH before OUTPUT: no ON-glitch at boot
		pinMode(_enPin, OUTPUT);
		pinMode(stepPin, OUTPUT);
		digitalWrite(stepPin, LOW);
		pinMode(dirPin, OUTPUT);
		digitalWrite(dirPin, PLATTER_REVERSE_DIR ? HIGH : LOW);

		platterStepPort = portOutputRegister(digitalPinToPort(stepPin));
		platterStepMask = digitalPinToBitMask(stepPin);

		const float motorRpm = PLATTER_RPM * (PLATTER_D_MM / PLATTER_PULLEY_D_MM)
							   * (1.0 + PLATTER_SPEED_TRIM_PCT / 100.0);
		_runHz = motorRpm / 60.0 * PLATTER_MOTOR_STEPS * PLATTER_MICROSTEPS;

		Serial.print("Platter step rate [Hz]: ");
		Serial.println(_runHz, 2);

		_valid = _runHz <= PLATTER_MAX_HZ && _runHz >= PLATTER_MIN_HZ * 2;
		if(!_valid) {
			Serial.println("Platter: step rate out of range, check "
						   "PLATTER_MICROSTEPS. Platter locked off.");
		}
		return _valid;
	}

	/**
	 * @brief Start or stop the platter (button action)
	 */
	void toggle()
	{
		switch(_state) {
		case PLATTER_STOPPED:
			start();
			break;
		case PLATTER_RAMP_DOWN:
			_state = PLATTER_RAMP_UP;
			Serial.println("Platter: Ramp up");
			break;
		case PLATTER_RAMP_UP:
		case PLATTER_RUNNING:
			_state = PLATTER_RAMP_DOWN;
			Serial.println("Platter: Ramp down");
			break;
		}
	}

	void update(timestamp currentTimeUs)
	{
		if(_state != PLATTER_RAMP_UP && _state != PLATTER_RAMP_DOWN) {
			return;
		}
		if(currentTimeUs - _lastRampUs < PLATTER_RAMP_TICK_US) {
			return;
		}
		const float dt = (currentTimeUs - _lastRampUs) * 1e-6;
		_lastRampUs = currentTimeUs;

		if(_state == PLATTER_RAMP_UP) {
			_rampPos += dt / PLATTER_RAMP_UP_S;
			if(_rampPos >= 1.0) {
				_rampPos = 1.0;
				set_step_rate(_runHz); // exact final speed
				_state = PLATTER_RUNNING;
				Serial.println("Platter: Running");
				return;
			}
		} else {
			_rampPos -= dt / PLATTER_RAMP_DOWN_S;
			if(_rampPos <= 0.0) {
				stop();
				Serial.println("Platter: Stopped");
				return;
			}
		}

		const float s = _rampPos * _rampPos * (3.0 - 2.0 * _rampPos); // smoothstep
		set_step_rate(PLATTER_MIN_HZ + (_runHz - PLATTER_MIN_HZ) * s);
	}

	bool is_running() const { return _state == PLATTER_RUNNING; }
	bool is_turning() const { return _state != PLATTER_STOPPED; }

  private:
	byte _enPin;
	PlatterState _state;
	float _runHz;	// step rate at full speed
	float _rampPos; // 0 = stopped, 1 = full speed
	timestamp _lastRampUs;
	bool _valid;

	void start()
	{
		if(!_valid) {
			return;
		}
		digitalWrite(_enPin, LOW); // driver ON
		delay(PLATTER_EN_SETTLE_MS);
		_rampPos = 0;
		set_step_rate(PLATTER_MIN_HZ);
		start_timer();
		_lastRampUs = micros();
		_state = PLATTER_RAMP_UP;
		Serial.println("Platter: Ramp up");
	}

	void stop()
	{
		stop_timer();
		delay(2);					// let the last step finish
		digitalWrite(_enPin, HIGH); // driver OFF
		_state = PLATTER_STOPPED;
	}

	void set_step_rate(float hz)
	{
		const uint32_t p = (uint32_t)((PLATTER_TIMER_HZ / hz) * 65536.0);
		noInterrupts();
		platterPeriodQ16 = p;
		interrupts();
	}

	void start_timer()
	{
		TCCR2B = 0; // stop
		TCCR2A = _BV(WGM21); // CTC: count to OCR2A, then start again at 0
		TCNT2 = 0;
		platterTicksLeft = 0; // first interrupt makes the first step
		OCR2A = PLATTER_MIN_CHUNK - 1;
		TIMSK2 = _BV(OCIE2A);
		TCCR2B = _BV(CS21); // prescaler 8
	}

	void stop_timer()
	{
		TCCR2B = 0;
		TIMSK2 = 0;
		*platterStepPort &= ~platterStepMask;
	}
};

#endif // PLATTER_H
