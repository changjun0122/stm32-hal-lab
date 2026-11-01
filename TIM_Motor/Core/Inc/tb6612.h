#ifndef __TB6612_H_
#define __TB6612_H_

#include <stdint.h>

/**
 * @brief 初始化TB6612（配置方向引脚与PWM，并使能输出）
 */
void TB6612_Init(void);

/**
 * @brief 控制电机前进
 * @param speed 速度值（0-100）
 */
void TB6612_Forward(uint8_t speed);

/**
 * @brief 控制电机后退
 * @param speed 速度值（0-100）
 */
void TB6612_Backward(uint8_t speed);

/**
 * @brief 电机刹车（短路制动）
 */
void TB6612_Brake(void);

/**
 * @brief 电机滑行（惯性停止）
 */
void TB6612_Coast(void);

#endif /* __TB6612_H_ */
