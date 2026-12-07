/*
 * STM32 + 运放调理 + 4~20mA 变送器采集示例（STM32F103 + HAL）
 * 对应文档：docs/00-基础/电工电子技术-模拟电子.md
 *
 * 硬件链路：
 *   4~20mA 变送器 --> 150Ω 采样电阻（0.6~3.0V） --> 运放电压跟随/同相放大 --> PA0(ADC1_IN0)
 *
 * 为什么加运放：
 *   1) 采样电阻输出阻抗高，ADC 采样保持电容会拉低读数 -> 跟随器做阻抗变换；
 *   2) 0.6~3.0V 只用了 12 位量程的 73%，同相放大 1.1 倍可接近满量程（注意别超过 3.3V）；
 *   3) 单电源运放要做中点偏置时，用 Vcc/2 虚地，不能直接照搬双电源电路。
 *
 * 编译环境：STM32CubeIDE / Keil（HAL 库）。纯计算函数可直接搬到 PC 端做单元测试。
 */

#include "stm32f1xx_hal.h"
#include <stdint.h>

/* ==================== 硬件参数（按实际改） ==================== */
#define VREF_VOLT        3.300f   /* 万用表实测 VDDA，不要写 3.3 就完事 */
#define ADC_FULL         4095.0f  /* 12 位 */
#define R_SHUNT_OHM      150.0f   /* 采样电阻，1% 金属膜 */
#define OPAMP_GAIN       1.0f     /* 跟随器=1.0；同相 1+Rf/R1，例如 1.1 */
#define SENSOR_MIN_MA    4.0f
#define SENSOR_MAX_MA    20.0f
#define SENSOR_MIN_PHYS  0.0f     /* 例：压力 0 MPa */
#define SENSOR_MAX_PHYS  1.6f     /* 例：压力 1.6 MPa */

/* 两点校准码值：分别让变送器输出 4mA / 20mA，读 ADC 原始值填进来 */
static uint16_t g_code_4mA = 745;    /* 理论 0.6V -> 745 */
static uint16_t g_code_20mA = 3723;  /* 理论 3.0V -> 3723 */

/* ==================== 采样与滤波 ==================== */

/* 5 次采样取中值：去掉脉冲干扰，比平均值抗单点异常 */
static uint16_t adc_read_median5(ADC_HandleTypeDef *hadc) {
    uint16_t v[5];
    for (int i = 0; i < 5; i++) {
        HAL_ADC_Start(hadc);
        HAL_ADC_PollForConversion(hadc, 10);   /* 10ms 超时，别用 HAL_MAX_DELAY 死等 */
        v[i] = (uint16_t)HAL_ADC_GetValue(hadc);
        HAL_ADC_Stop(hadc);
    }
    /* 插入排序取中间 */
    for (int i = 1; i < 5; i++) {
        uint16_t key = v[i];
        int j = i - 1;
        while (j >= 0 && v[j] > key) { v[j + 1] = v[j]; j--; }
        v[j + 1] = key;
    }
    return v[2];
}

/* 一阶低通（指数滑动平均）：y += alpha*(x-y)，alpha 越小越平滑、越滞后
 * alpha 与截止频率的关系：fc ≈ alpha/(2*pi*Ts)，Ts 为调用周期 */
static float lowpass(float y, float x, float alpha) {
    return y + alpha * (x - y);
}

/* ==================== 换算 ==================== */

/* 码值 -> 运放输出端电压 */
static float code_to_voltage(uint16_t code) {
    return (float)code * VREF_VOLT / ADC_FULL;
}

/* 运放输出 -> 采样电阻电压（除以增益） */
static float voltage_to_shunt(float v_out) {
    return v_out / OPAMP_GAIN;
}

/* 采样电阻电压 -> 环路电流（mA） */
static float shunt_to_current_ma(float v_shunt) {
    return v_shunt / R_SHUNT_OHM * 1000.0f;
}

/* 两点校准：用实测码值线性映射到 4~20mA，消掉电阻公差与 Vref 误差
 * I = 4 + (code - code4) * 16 / (code20 - code4)   （单位 mA） */
static float code_to_current_calibrated(uint16_t code) {
    float span = (float)g_code_20mA - (float)g_code_4mA;
    if (span <= 0.0f) return SENSOR_MIN_MA;            /* 校准值非法，退回下限 */
    float i = SENSOR_MIN_MA + ((float)code - (float)g_code_4mA) * 16.0f / span;
    if (i < SENSOR_MIN_MA) i = SENSOR_MIN_MA;          /* 断线时电流为 0，钳到下限 */
    if (i > SENSOR_MAX_MA) i = SENSOR_MAX_MA;
    return i;
}

/* 电流 -> 物理量（线性变送器） */
static float current_to_physical(float i_ma) {
    float ratio = (i_ma - SENSOR_MIN_MA) / (SENSOR_MAX_MA - SENSOR_MIN_MA);
    return SENSOR_MIN_PHYS + ratio * (SENSOR_MAX_PHYS - SENSOR_MIN_PHYS);
}

/* 断线检测：4~20mA 体系里，电流 < 3.5mA 基本就是断线/变送器掉电
 * （0mA 不是 0% 量程，而是故障信号） */
static uint8_t loop_is_broken(float i_ma) {
    return (i_ma < 3.5f) ? 1 : 0;
}

/* ==================== 初始化 ==================== */

/* CubeMX 在 main.c 里生成，这里只做声明，避免隐式声明警告 */
void SystemClock_Config(void);

void adc_init(ADC_HandleTypeDef *hadc) {
    /* CubeMX 里配：ADC1_IN0(PA0)，12 位，连续转换关闭，软件触发
     * 采样时间建议 ≥ 55.5 cycles（采样电阻经运放后仍有 kΩ 级内阻 + RC 滤波） */
    (void)hadc;
}

/* ==================== 主循环示例 ==================== */

int main(void) {
    HAL_Init();
    SystemClock_Config();          /* CubeMX 生成 */

    ADC_HandleTypeDef hadc1;       /* 实际由 CubeMX 初始化 */
    adc_init(&hadc1);

    float filtered = 0.0f;

    while (1) {
        uint16_t code = adc_read_median5(&hadc1);

        /* 先做电压域滤波：滤波放在物理量域也可以，但线性系统里等价 */
        float v_out = code_to_voltage(code);
        filtered = lowpass(filtered, v_out, 0.1f);   /* 10Hz 左右响应，按需调 */

        float v_shunt = voltage_to_shunt(filtered);
        float i_ma = shunt_to_current_ma(v_shunt);
        float i_cal = code_to_current_calibrated(code);   /* 生产上用这条 */

        if (loop_is_broken(i_ma)) {
            /* 故障处理：上报断线、保持上次有效值、或停机 */
        } else {
            float phys = current_to_physical(i_cal);
            (void)phys;
        }

        HAL_Delay(20);   /* 50Hz 采样节拍 */
    }
}