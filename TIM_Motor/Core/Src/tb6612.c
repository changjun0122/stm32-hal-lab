/**
 * @file tb6612.c
 * @brief TB6612FNG 单电机（A通道）驱动实现
 *
 * 接线：PWMA = PB9(TIM4_CH4)、AIN1 = PB5、AIN2 = PB4、STBY 直接接 3.3V
 * 调速：PWMA 输出 10kHz PWM，占空比 0~100% 对应速度 0~100
 */

#include "tb6612.h"
#include "main.h"

/* ============ 引脚/定时器配置（接线变更时只改这里） ============ */
#define AIN1_PORT   GPIOB
#define AIN1_PIN    GPIO_PIN_5
#define AIN2_PORT   GPIOB
#define AIN2_PIN    GPIO_PIN_4

#define PWMA_TIM    (&htim4)
#define PWMA_CH     TIM_CHANNEL_4

/** @brief 最大速度值（对应 100% 占空比） */
#define MAX_SPEED   100
/* ============================================================== */

/** @brief PWMA 所用定时器句柄（TIM4_CH4 -> PB9） */
static TIM_HandleTypeDef htim4;

/**
 * @brief 配置 TIM4_CH4 为 PWM 输出：72MHz / 72 / 100 = 10kHz
 */
static void TB6612_PWM_Init(void)
{
    TIM_ClockConfigTypeDef sClockSourceConfig = {0};
    TIM_MasterConfigTypeDef sMasterConfig = {0};
    TIM_OC_InitTypeDef sConfigOC = {0};

    htim4.Instance = TIM4;
    htim4.Init.Prescaler = 72 - 1;
    htim4.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim4.Init.Period = 100 - 1;
    htim4.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim4.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    HAL_TIM_Base_Init(&htim4);

    sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
    HAL_TIM_ConfigClockSource(&htim4, &sClockSourceConfig);
    HAL_TIM_PWM_Init(&htim4);

    sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
    sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
    HAL_TIMEx_MasterConfigSynchronization(&htim4, &sMasterConfig);

    sConfigOC.OCMode = TIM_OCMODE_PWM1;
    sConfigOC.Pulse = 0;
    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
    sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
    HAL_TIM_PWM_ConfigChannel(&htim4, &sConfigOC, PWMA_CH);
}

/**
 * @brief 设置 PWMA 占空比
 * @param speed 速度值（0-100）
 */
static void TB6612_SetSpeed(uint8_t speed)
{
    if (speed > MAX_SPEED)
        speed = MAX_SPEED;
    __HAL_TIM_SET_COMPARE(PWMA_TIM, PWMA_CH, speed);
}

/**
 * @brief 初始化TB6612
 */
void TB6612_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* 使能 GPIOB 与 TIM4 时钟 */
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_TIM4_CLK_ENABLE();

    /* PWMA(PB9) -> TIM4_CH4 复用推挽 */
    GPIO_InitStruct.Pin = GPIO_PIN_9;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    /* AIN1(PB5)、AIN2(PB4) -> 普通推挽输出 */
    GPIO_InitStruct.Pin = AIN1_PIN | AIN2_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    TB6612_PWM_Init();
    HAL_TIM_PWM_Start(PWMA_TIM, PWMA_CH);

    TB6612_Coast();  /* 上电默认停转 */
}

/**
 * @brief 控制电机前进
 */
void TB6612_Forward(uint8_t speed)
{
    HAL_GPIO_WritePin(AIN1_PORT, AIN1_PIN, GPIO_PIN_SET);
    HAL_GPIO_WritePin(AIN2_PORT, AIN2_PIN, GPIO_PIN_RESET);
    TB6612_SetSpeed(speed);
}

/**
 * @brief 控制电机后退
 */
void TB6612_Backward(uint8_t speed)
{
    HAL_GPIO_WritePin(AIN1_PORT, AIN1_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(AIN2_PORT, AIN2_PIN, GPIO_PIN_SET);
    TB6612_SetSpeed(speed);
}

/**
 * @brief 电机刹车（AIN1 = AIN2 = 1，短路制动）
 */
void TB6612_Brake(void)
{
    HAL_GPIO_WritePin(AIN1_PORT, AIN1_PIN, GPIO_PIN_SET);
    HAL_GPIO_WritePin(AIN2_PORT, AIN2_PIN, GPIO_PIN_SET);
}

/**
 * @brief 电机滑行（AIN1 = AIN2 = 0，输出关断）
 */
void TB6612_Coast(void)
{
    HAL_GPIO_WritePin(AIN1_PORT, AIN1_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(AIN2_PORT, AIN2_PIN, GPIO_PIN_RESET);
}
