/*
 * display.h
 *
 *  Created on: 2026年10月12日
 *      Author: 35231
 */

#ifndef INC_DISPLAY_H_
#define INC_DISPLAY_H_
#include "stdint.h"
extern uint8_t DisplayBuffer[4];
extern const uint16_t DIGIT_PINS[4];

void DisplayScan(void);

#endif /* INC_DISPLAY_H_ */
