/*
 * 电工电子技术-数字电子示例
 * 逻辑门、全加器、七段译码、同步计数器、按键消抖
 * 用途：机电知识库 code/c_lang，配合 docs/00-基础/电工电子技术-数字电子.md
 *
 * 编译：tcc -run digital_logic.c   （或 gcc digital_logic.c -o digital_logic）
 */

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

/* ============ 1. 基本逻辑门 ============ */
static int gate_and(int a, int b)  { return a && b; }
static int gate_or(int a, int b)   { return a || b; }
static int gate_xor(int a, int b)  { return a ^ b; }
static int gate_nand(int a, int b) { return !(a && b); }
static int gate_nor(int a, int b)  { return !(a || b); }

/* ============ 2. 组合逻辑：全加器 ============ */
/*
 * 半加器：S = A ^ B，C = A & B
 * 全加器：S = A ^ B ^ Cin
 *         Cout = AB + Cin(A ^ B) = (A & B) | (Cin & (A ^ B))
 */
static int half_adder(int a, int b, int *carry) {
    *carry = a & b;
    return a ^ b;
}

static int full_adder(int a, int b, int cin, int *cout) {
    int c1, c2;
    int s1 = half_adder(a, b, &c1);
    int s  = half_adder(s1, cin, &c2);
    *cout = c1 | c2;
    return s;
}

/* 4 位行波进位加法器：返回低 4 位和，*cout 为第 4 位进位 */
static uint8_t add4(uint8_t a, uint8_t b, int cin, int *cout) {
    uint8_t sum = 0;
    int c = cin;
    for (int i = 0; i < 4; ++i) {
        int s;
        int bit = full_adder((a >> i) & 1, (b >> i) & 1, c, &c);
        if (bit) sum |= (uint8_t)(1u << i);
    }
    *cout = c;
    return sum;
}

/* 多数表决函数：与全加器进位项同构 */
static int majority(int a, int b, int c) {
    return (a & b) | (a & c) | (b & c);
}

/* ============ 3. 组合逻辑：七段译码 ============ */
/*
 * 位定义：bit0=a, bit1=b, bit2=c, bit3=d, bit4=e, bit5=f, bit6=g
 * 1 = 段亮。共阳极数码管需要按位取反后再输出。
 */
static uint8_t seven_seg_decode(uint8_t digit) {
    static const uint8_t map[10] = {
        0x3F, /* 0: abcdef  */
        0x06, /* 1: bc      */
        0x5B, /* 2: abdeg   */
        0x4F, /* 3: abcdg   */
        0x66, /* 4: bcfg    */
        0x6D, /* 5: acdfg   */
        0x7D, /* 6: acdefg  */
        0x07, /* 7: abc     */
        0x7F, /* 8: abcdefg */
        0x6F  /* 9: abcdfg  */
    };
    return (digit < 10) ? map[digit] : 0x00;
}

static void print_segments(uint8_t mask) {
    const char names[7] = {'a', 'b', 'c', 'd', 'e', 'f', 'g'};
    for (int i = 0; i < 7; ++i) {
        putchar((mask & (1u << i)) ? names[i] : '.');
    }
}

/* ============ 4. 时序逻辑：D 触发器与同步模 10 计数器 ============ */
typedef struct {
    bool q;
    bool last_clk;
} dff_t;

static void dff_init(dff_t *ff, bool q) {
    ff->q = q;
    ff->last_clk = false;
}

/* 上升沿采样：只有 clk 从 0 变 1 时才更新 q */
static bool dff_tick(dff_t *ff, bool d, bool clk) {
    if (clk && !ff->last_clk) {
        ff->q = d;
    }
    ff->last_clk = clk;
    return ff->q;
}

/*
 * 同步模 10 计数器：
 * 正常时按二进制加 1；检测到当前状态 9（1001）时，下一状态强制为 0。
 * 所有 D 输入先算好，再同一个时钟沿更新，避免异步复位毛刺。
 */
static uint8_t sync_mod10_state(const dff_t ff[4]) {
    return (uint8_t)((ff[0].q ? 1u : 0u) |
                     (ff[1].q ? 2u : 0u) |
                     (ff[2].q ? 4u : 0u) |
                     (ff[3].q ? 8u : 0u));
}

static uint8_t sync_mod10_step(dff_t ff[4], bool enable, bool clk) {
    bool q0 = ff[0].q;
    bool q1 = ff[1].q;
    bool q2 = ff[2].q;
    bool q3 = ff[3].q;

    bool at9 = enable && q3 && !q2 && !q1 && q0;

    bool c0 = q0 && enable;
    bool c1 = q1 && c0;
    bool c2 = q2 && c1;

    bool d0 = at9 ? false : (q0 ^ enable);
    bool d1 = at9 ? false : (q1 ^ c0);
    bool d2 = at9 ? false : (q2 ^ c1);
    bool d3 = at9 ? false : (q3 ^ c2);

    dff_tick(&ff[0], d0, clk);
    dff_tick(&ff[1], d1, clk);
    dff_tick(&ff[2], d2, clk);
    dff_tick(&ff[3], d3, clk);

    return sync_mod10_state(ff);
}

/* ============ 5. 时序逻辑：按键消抖 ============ */
typedef struct {
    bool stable;
    uint8_t count;
} debounce_t;

static void debounce_init(debounce_t *db, bool initial) {
    db->stable = initial;
    db->count = 0;
}

/* 每 10ms 调用一次；连续 3 次采样一致才更新，约 30ms 消抖 */
static bool debounce_update(debounce_t *db, bool raw) {
    if (raw == db->stable) {
        db->count = 0;
        return db->stable;
    }
    if (++db->count >= 3) {
        db->stable = raw;
        db->count = 0;
    }
    return db->stable;
}

/* ============ 主程序：算例演示 ============ */
int main(void) {
    printf("===== 1. Gate truth tables =====\n");
    printf("A B | AND OR XOR NAND NOR\n");
    for (int a = 0; a <= 1; ++a) {
        for (int b = 0; b <= 1; ++b) {
            printf("%d %d |  %d   %d   %d    %d    %d\n",
                   a, b, gate_and(a, b), gate_or(a, b), gate_xor(a, b),
                   gate_nand(a, b), gate_nor(a, b));
        }
    }

    printf("\n===== 2. Full adder =====\n");
    printf("A B Cin | Sum Cout\n");
    for (int a = 0; a <= 1; ++a) {
        for (int b = 0; b <= 1; ++b) {
            for (int cin = 0; cin <= 1; ++cin) {
                int cout;
                int sum = full_adder(a, b, cin, &cout);
                printf("%d %d  %d  |  %d    %d\n", a, b, cin, sum, cout);
            }
        }
    }

    int carry;
    uint8_t s1 = add4(9, 6, 0, &carry);
    printf("4-bit: 9 + 6 + 0 = %u, carry = %d\n", s1, carry);
    uint8_t s2 = add4(15, 1, 0, &carry);
    printf("4-bit: 15 + 1 + 0 = %u, carry = %d (overflow)\n", s2, carry);
    printf("majority(1,0,1) = %d\n", majority(1, 0, 1));

    printf("\n===== 3. Seven-segment decode =====\n");
    for (uint8_t d = 0; d <= 9; ++d) {
        uint8_t mask = seven_seg_decode(d);
        printf("%u : 0x%02X  ", d, mask);
        print_segments(mask);
        putchar('\n');
    }

    printf("\n===== 4. Synchronous mod-10 counter =====\n");
    dff_t ff[4];
    for (int i = 0; i < 4; ++i) dff_init(&ff[i], false);

    printf("%u", sync_mod10_state(ff));
    for (int i = 0; i < 10; ++i) {
        sync_mod10_step(ff, true, false);       /* 时钟低电平 */
        uint8_t count = sync_mod10_step(ff, true, true); /* 上升沿 */
        printf(" -> %u", count);
    }
    putchar('\n');

    printf("\n===== 5. Debounce =====\n");
    const bool raw_samples[] = {0, 0, 1, 0, 1, 1, 1, 0, 0, 0};
    debounce_t db;
    debounce_init(&db, false);
    printf("sample raw stable\n");
    for (int i = 0; i < (int)(sizeof(raw_samples) / sizeof(raw_samples[0])); ++i) {
        bool out = debounce_update(&db, raw_samples[i]);
        printf("  %d     %d    %d\n", i, raw_samples[i], out);
    }

    return 0;
}
