#ifndef CONSTANTS_H
#define CONSTANTS_H

#include "Arduino.h"
typedef unsigned long timestamp;

// TODO: Fix or remove servo class
enum ServoDirection { LEFT, RIGHT };

enum StepperDirection {
	STEPPER_CLOCKWISE = HIGH,
	STEPPER_COUNTER_CLOCKWISE = LOW
};

#endif // CONSTANTS_H
