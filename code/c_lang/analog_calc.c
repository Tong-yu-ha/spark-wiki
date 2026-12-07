/*
 * 电工电子技术-模拟电子计算示例
 * 二极管、三极管工作区、运放放大
 * 用途：机电知识库 code/c_lang，配合 docs/00-基础/电工电子技术-模拟电子.md
 */

#include <stdio.h>

/* ============ 1. 二极管 ============ */
/* 硅管正向压降约 0.7V，锗管约 0.3V */
#define SI_DIODE_VF 0.7
#define GE_DIODE_VF 0.3

/* 整流后电压：交流有效值 U，整流后直流约 0.9*U（全波），带电容滤波约 1.4*U */
double rectifier_dc(double rms_u, bool with_capacitor) {
    if (with_capacitor) return rms_u * 1.4;  // 带电容滤波
    return rms_u * 0.9;                       // 无电容，全波整流
}

/* ============ 2. 三极管放大电路 ============ */
/* 判断工作区：算 U_CE */
/* 放大条件：U_BE ≈ 0.7V, U_CE > U_BE（约 0.7V） */
/* 饱和：U_CE ≈ 0.3V */

typedef enum { REGION_CUTOFF, REGION_AMPLIFY, REGION_SATURATION } BJT_Region;

BJT_Region bjt_region(double u_be, double u_ce) {
    if (u_be < 0.5) return REGION_CUTOFF;        // 发射结未正偏，截止
    if (u_ce < 0.4) return REGION_SATURATION;    // 集电结正偏，饱和
    return REGION_AMPLIFY;                        // 放大区
}

/* 集电极电流：I_C = beta * I_B */
double bjt_collector_current(double beta, double i_b) {
    return beta * i_b;
}

/* 三极管放大增益（共射）：A_v = -beta * R_C / R_BE（简化） */
double bjt_voltage_gain(double beta, double r_c, double r_be) {
    if (r_be <= 0) return 0;
    return -beta * r_c / r_be;
}

/* ============ 3. 运算放大器 ============ */
/* 虚短虚断分析 */

/* 反相放大：A_v = -Rf / R1 */
double opamp_inverting_gain(double r_f, double r_1) {
    if (r_1 <= 0) return 0;
    return -r_f / r_1;
}

/* 同相放大：A_v = 1 + Rf / R1 */
double opamp_non_inverting_gain(double r_f, double r_1) {
    if (r_1 <= 0) return 1;
    return 1.0 + r_f / r_1;
}

/* 电压跟随器：A_v = 1 */
double opamp_voltage_follower(void) {
    return 1.0;
}

/* ============ 主程序：算例演示 ============ */
int main(void) {
    printf("=== 二极管 ===\n");
    double rms = 12.0;
    printf("12V 交流，全波整流无电容: %.2f V\n", rectifier_dc(rms, false));
    printf("12V 交流，带电容滤波: %.2f V\n", rectifier_dc(rms, true));

    printf("\n=== 三极管 ===\n");
    double u_be = 0.7, u_ce = 5.0;
    BJT_Region reg = bjt_region(u_be, u_ce);
    const char *rname = reg == REGION_CUTOFF ? "截止" : reg == REGION_SATURATION ? "饱和" : "放大";
    printf("U_BE=%.1fV, U_CE=%.1fV → 工作区: %s\n", u_be, u_ce, rname);

    double beta = 100, i_b = 0.02;  // 20mA? 实际 mA
    printf("beta=%.0f, I_B=%.1f mA → I_C=%.1f mA\n", beta, i_b, bjt_collector_current(beta, i_b));

    printf("\n=== 运放 ===\n");
    double r_f = 10000, r_1 = 1000;
    printf("反相放大 Rf=10k, R1=1k → A_v=%.1f\n", opamp_inverting_gain(r_f, r_1));
    printf("同相放大 Rf=10k, R1=1k → A_v=%.1f\n", opamp_non_inverting_gain(r_f, r_1));
    printf("电压跟随器 → A_v=%.1f\n", opamp_voltage_follower());

    return 0;
}
