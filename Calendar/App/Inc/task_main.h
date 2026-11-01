/*
 * task_main.h
 *
 *  Created on: 2026年10月21日
 *      Author: 35231
 */

#ifndef INC_TASK_MAIN_H_
#define INC_TASK_MAIN_H_

#include "kk_rtc.h"
#include "oled.h"
#include "usart.h"
#include "kk_knob.h"
#include <stdio.h>
#include <string.h>

void MainTask();
void MainTaskInit();
void showCursor();
#endif /* INC_TASK_MAIN_H_ */
