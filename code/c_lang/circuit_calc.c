/*
 * 电工电子技术-电路基础计算示例
 * 欧姆定律、串并联等效电阻、RC时间常数
 * 用途：机电知识库 code/c_lang，配合 docs/00-基础/电工电子技术-电路基础.md
 */

#include <stdio.h>
#include <math.h>

/* ============ 1. 欧姆定律 ============ */
/* I = U / R，单位：U 伏特，R 欧姆，I 安培 */
double ohm_law_current(double u, double r) {
    if (r <= 0) return -1;  // 电阻不能为0或负
    return u / r;
}

/* ============ 2. 串联等效电阻 ============ */
/* R总 = R1 + R2 + ... + Rn */
double series_resistance(const double *rs, int n) {
    double total = 0;
    for (int i = 0; i < n; i++) total += rs[i];
    return total;
}

/* ============ 3. 并联等效电阻 ============ */
/* 1/R总 = 1/R1 + 1/R2 + ... + 1/Rn */
double parallel_resistance(const double *rs, int n) {
    double inv = 0;
    for (int i = 0; i < n; i++) {
        if (rs[i] <= 0) return -1;  // 并联电阻不能为0
        inv += 1.0 / rs[i];
    }
    if (inv <= 0) return -1;
    return 1.0 / inv;
}

/* ============ 4. RC 时间常数与充放电 ============ */
/* 时间常数 tau = R * C，单位：R 欧姆，C 法拉，tau 秒 */
double rc_time_constant(double r, double c) {
    return r * c;
}

/* 充电电压：u(t) = Umax * (1 - e^(-t/tau)) */
double rc_charge_voltage(double umax, double t, double tau) {
    if (tau <= 0) return umax;  // 避免除零
    return umax * (1.0 - exp(-t / tau));
}

/* 放电电压：u(t) = Umax * e^(-t/tau) */
double rc_discharge_voltage(double umax, double t, double tau) {
    if (tau <= 0) return 0;
    return umax * exp(-t / tau);
}

/* ============ 主程序：算例演示 ============ */
int main(void) {
    printf("=== 欧姆定律 ===\n");
    double u = 5.0, r = 1000.0;  // 5V, 1kΩ
    double i = ohm_law_current(u, r);
    printf("U=%.1fV, R=%.0fΩ → I=%.4fA = %.2f mA\n", u, r, i, i * 1000);

    printf("\n=== 串联电阻 ===\n");
    double rs[] = {1000, 2000, 3000};
    double r_ser = series_resistance(rs, 3);
    printf("1k+2k+3k → R总=%.0fΩ\n", r_ser);

    printf("\n=== 并联电阻 ===\n");
    double rp[] = {1000, 2000, 3000};
    double r_par = parallel_resistance(rp, 3);
    printf("1k||2k||3k → R总=%.2fΩ\n", r_par);

    printf("\n=== RC 电路 ===\n");
    double r_rc = 10000.0, c = 1e-4;  // 10kΩ, 100μF（注意别和上面的 r 重名，C 同一作用域不能重复定义）
    double tau = rc_time_constant(r_rc, c);
    printf("R=%.0fΩ, C=%.0fμF → tau=%.4f s\n", r_rc, c * 1e6, tau);

    double umax = 5.0;
    printf("充电 1τ: %.3f V (63.2%%)\n", rc_charge_voltage(umax, tau, tau));
    printf("充电 3τ: %.3f V\n", rc_charge_voltage(umax, 3 * tau, tau));
    printf("充电 5τ: %.3f V (基本充满)\n", rc_charge_voltage(umax, 5 * tau, tau));

    printf("放电 1τ: %.3f V (36.8%%)\n", rc_discharge_voltage(umax, tau, tau));
    printf("放电 5τ: %.3f V\n", rc_discharge_voltage(umax, 5 * tau, tau));

    return 0;
}
