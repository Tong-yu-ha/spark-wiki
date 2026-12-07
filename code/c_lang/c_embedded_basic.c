/*
 * C语言-嵌入式基础示例
 * 涵盖：指针、结构体、位操作、宏、volatile、const
 * 用途：机电知识库 code/c_lang，配合 docs/00-基础/C语言-嵌入式C基础.md
 */

#include <stdint.h>
#include <stdbool.h>

/* ============ 1. 位操作：寄存器控制 ============ */
/* 嵌入式里最常用：一个字节里操作某几个位 */

#define BIT(n)          (1UL << (n))          // 取第n位为1
#define SET_BIT(reg,n)  ((reg) |= BIT(n))    // 置1
#define CLR_BIT(reg,n)  ((reg) &= ~BIT(n))   // 清0
#define GET_BIT(reg,n)  (((reg) >> (n)) & 1U) // 读位

/* 例如：控制 LED，假设 LED 在 GPIOA 的第 5 位 */
volatile uint32_t *GPIOA = (volatile uint32_t *)0x48000000; // 假设基地址

void led_on(void)  { SET_BIT(*GPIOA, 5); }
void led_off(void) { CLR_BIT(*GPIOA, 5); }
bool led_status(void) { return GET_BIT(*GPIOA, 5); }

/* ============ 2. 宏：常量与代码替换 ============ */
#define ARRAY_SIZE(a)  (sizeof(a) / sizeof((a)[0]))
#define MIN(a, b)      ((a) < (b) ? (a) : (b))

/* ============ 3. 结构体：寄存器组/配置打包 ============ */
typedef struct {
    volatile uint32_t CR;     // 控制寄存器
    volatile uint32_t SR;     // 状态寄存器
    volatile uint32_t DR;     // 数据寄存器
} Timer_t;

/* 假设定时器基地址 0x40000000 */
Timer_t *timer0 = (Timer_t *)0x40000000;

void timer_enable(void) { timer0->CR |= BIT(0); }

/* ============ 4. 指针：访问寄存器与数组 ============ */
/* 指针本质是地址，嵌入式里大量用指针访问硬件 */

void write_reg(volatile uint32_t *reg, uint32_t val) {
    *reg = val;
}

uint32_t read_reg(volatile uint32_t *reg) {
    return *reg;
}

/* ============ 5. volatile：防止编译器优化 ============ */
/* 硬件寄存器、中断中修改的变量必须用 volatile，否则编译器可能"优化掉"读取 */

volatile uint8_t g_flag = 0;   // 中断里会改，主循环会读

void isr_handler(void) {
    g_flag = 1;   // 模拟中断里置位
}

/* ============ 6. const：保护只读数据 ============ */
/* const 变量放只读区，防止被误改，还能节省 RAM */

const uint8_t lookup_table[16] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
    0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F
};

uint8_t hex_to_nibble(uint8_t h) {
    return lookup_table[h & 0x0F];
}

/* ============ 主程序示例 ============ */
int main(void) {
    led_on();
    timer_enable();
    write_reg(&timer0->DR, 0x1234);

    while (1) {
        if (g_flag) {          // 主循环等中断标志
            led_off();
            g_flag = 0;
        }
    }
    return 0;
}
