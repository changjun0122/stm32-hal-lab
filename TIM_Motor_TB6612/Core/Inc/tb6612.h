/**
 * @file tb6612.h
 * @brief TB6612双H桥电机驱动器控制头文件
 *        接线：PWMA = PB9(TIM4_CH4)，AIN1 = PB5，AIN2 = PB4
 */

#ifndef __TB6612_H
#define __TB6612_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx_hal.h"

void TB6612_Init(void);
void TB6612_Forward(uint8_t speed);
void TB6612_Backward(uint8_t speed);
void TB6612_Brake(void);
void TB6612_Coast(void);

#ifdef __cplusplus
}
#endif

#endif /* __TB6612_H */
