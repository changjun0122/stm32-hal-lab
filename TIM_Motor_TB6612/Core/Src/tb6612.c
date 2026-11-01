/**
 * @file tb6612.c
 * @brief TB6612双H桥电机驱动器控制实现
 *        接线：PWMA = PB9(TIM4_CH4)，AIN1 = PB5，AIN2 = PB4
 */

#include "tb6612.h"
#include "main.h"
#include "tim.h"

/** @brief PWMA所在定时器及通道 */
#define PWMA_TIM &htim4
#define PWMA_CH  TIM_CHANNEL_4

/** @brief 最大PWM比较值（TIM4 Period=100-1，合法范围0~99） */
#define MAX_DUTY 99

/**
 * @brief 设置PWMA占空比
 * @param duty 占空比值（0~99）
 */
static void __SetPWM(uint8_t duty)
{
    if (duty > MAX_DUTY)
        duty = MAX_DUTY;
    __HAL_TIM_SET_COMPARE(PWMA_TIM, PWMA_CH, duty);
}

/**
 * @brief 初始化：启动PWMA的PWM，AIN1/AIN2输出低（电机滑行停止）
 */
void TB6612_Init(void)
{
    HAL_TIM_PWM_Start(PWMA_TIM, PWMA_CH);
    HAL_GPIO_WritePin(AIN1_GPIO_Port, AIN1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(AIN2_GPIO_Port, AIN2_Pin, GPIO_PIN_RESET);
}

/**
 * @brief 正转  AIN1=1，AIN2=0
 * @param speed 速度值（0~99）
 */
void TB6612_Forward(uint8_t speed)
{
    HAL_GPIO_WritePin(AIN1_GPIO_Port, AIN1_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(AIN2_GPIO_Port, AIN2_Pin, GPIO_PIN_RESET);
    __SetPWM(speed);
}

/**
 * @brief 反转  AIN1=0，AIN2=1
 * @param speed 速度值（0~99）
 */
void TB6612_Backward(uint8_t speed)
{
    HAL_GPIO_WritePin(AIN1_GPIO_Port, AIN1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(AIN2_GPIO_Port, AIN2_Pin, GPIO_PIN_SET);
    __SetPWM(speed);
}

/**
 * @brief 刹车  AIN1=AIN2=1（电机两极短接制动）
 */
void TB6612_Brake(void)
{
    HAL_GPIO_WritePin(AIN1_GPIO_Port, AIN1_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(AIN2_GPIO_Port, AIN2_Pin, GPIO_PIN_SET);
    __SetPWM(MAX_DUTY);
}

/**
 * @brief 滑行  AIN1=AIN2=0（电机自由停止）
 */
void TB6612_Coast(void)
{
    HAL_GPIO_WritePin(AIN1_GPIO_Port, AIN1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(AIN2_GPIO_Port, AIN2_Pin, GPIO_PIN_RESET);
    __SetPWM(0);
}
