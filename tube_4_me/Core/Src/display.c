/*
 * display.c
 *
 *  Created on: 2026年10月12日
 *      Author: 35231
 */

#include "display.h"
#include "main.h"

// 共阳数码管段码表：0亮1灭
const uint8_t SEG_CODE[10] = {
    0xC0, // 0  -> 1100 0000 (a,b,c,d,e,f亮, g,dp灭)
    0xF9, // 1
    0xA4, // 2
    0xB0, // 3
    0x99, // 4
    0x92, // 5
    0x82, // 6
    0xF8, // 7
    0x80, // 8
    0x90  // 9
};

void DisplayScan(void) {
    static uint8_t digit = 0;

    // 1. 消隐：位选全部拉低（关掉所有位，防止鬼影）
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_10 | GPIO_PIN_11, GPIO_PIN_RESET);

    // 2. 取当前位的段码
    uint8_t seg = SEG_CODE[DisplayBuffer[digit]];

    // 3. 段选输出：直接写入 ODR，0就是低电平（亮），1就是高电平（灭）
    GPIOA->ODR = (GPIOA->ODR & 0xFF00) | (uint16_t)seg; // 不要取反！

    // 4. 位选拉高，选中当前位
    HAL_GPIO_WritePin(GPIOB, DIGIT_PINS[digit], GPIO_PIN_SET);

    // 5. 切换下一位
    digit = (digit + 1) & 0x03;
}

