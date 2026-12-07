/*
 * STM32 + 74HC595 驱动一位七段数码管
 * 用途：机电知识库 code/stm32，配合 docs/00-基础/电工电子技术-数字电子.md
 *
 * 接线（共阳极数码管，低电平点亮）：
 *   PA0 -> 74HC595 SER   (DS, 串行数据)
 *   PA1 -> 74HC595 SRCLK (SHCP, 移位时钟)
 *   PA2 -> 74HC595 RCLK  (STCP, 锁存时钟)
 *   PA3 -> 74HC595 OE    (低电平使能；也可直接接 GND)
 *   Q0..Q6 -> 段 a..g，每段串 330Ω
 *   Q7 悬空
 *
 * 注意：74HC595 供 5V 时，3.3V 的 STM32 输出达不到 74HC 的 VIH，
 *       应选 74HCT595 / 74AHCT595，或做电平转换。
 */

#include "stm32f1xx_hal.h"

#define SER_GPIO_Port   GPIOA
#define SER_Pin         GPIO_PIN_0
#define SRCLK_GPIO_Port GPIOA
#define SRCLK_Pin       GPIO_PIN_1
#define RCLK_GPIO_Port  GPIOA
#define RCLK_Pin        GPIO_PIN_2
#define OE_GPIO_Port    GPIOA
#define OE_Pin          GPIO_PIN_3

/* 共阳极数码管：1 表示段亮，写入 595 前取反（输出低电平点亮） */
static const uint8_t SEG_ACTIVE_HIGH[10] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66,
    0x6D, 0x7D, 0x07, 0x7F, 0x6F
};

static void hc595_pulse(GPIO_TypeDef *port, uint16_t pin) {
    HAL_GPIO_WritePin(port, pin, GPIO_PIN_SET);
    for (volatile int i = 0; i < 4; ++i) {
        __NOP();                 /* 约几十 ns，长排线时按需加长 */
    }
    HAL_GPIO_WritePin(port, pin, GPIO_PIN_RESET);
}

/* 8 位串行移入，MSB 先出；最后统一锁存，输出不会逐位闪 */
static void hc595_write8(uint8_t data) {
    for (int i = 7; i >= 0; --i) {
        HAL_GPIO_WritePin(SER_GPIO_Port, SER_Pin,
                          (data & (1u << i)) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        hc595_pulse(SRCLK_GPIO_Port, SRCLK_Pin);
    }
    hc595_pulse(RCLK_GPIO_Port, RCLK_Pin);
}

static void hc595_show_digit(uint8_t digit) {
    if (digit > 9) return;
    uint8_t active_low = (uint8_t)~SEG_ACTIVE_HIGH[digit];
    hc595_write8(active_low);
}

int main(void) {
    HAL_Init();
    SystemClock_Config();        /* CubeMX 生成 */
    MX_GPIO_Init();              /* PA0~PA3 配置为推挽输出，初始低电平 */

    HAL_GPIO_WritePin(OE_GPIO_Port, OE_Pin, GPIO_PIN_SET);   /* 先关闭输出 */
    hc595_write8(0xFF);          /* 共阳极全灭：输出全高，先清空显示 */
    HAL_GPIO_WritePin(OE_GPIO_Port, OE_Pin, GPIO_PIN_RESET); /* 再使能输出 */

    for (;;) {
        for (uint8_t d = 0; d <= 9; ++d) {
            hc595_show_digit(d);
            HAL_Delay(500);
        }
    }
}
