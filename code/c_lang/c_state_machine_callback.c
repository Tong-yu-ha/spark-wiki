/*
 * C语言-状态机与函数指针示例
 * 嵌入式C进阶：用状态机组织逻辑，用函数指针做回调
 * 用途：机电知识库 code/c_lang，配合 docs/00-基础/C语言-状态机与函数指针.md
 */

#include <stdint.h>
#include <stdbool.h>

/* ============ 1. 有限状态机（FSM）============ */

typedef enum {
    STATE_IDLE = 0,    // 空闲
    STATE_RUNNING,     // 运行
    STATE_PAUSED,      // 暂停
    STATE_ERROR,       // 出错
    STATE_COUNT
} State_t;

/* 状态机结构：当前状态 + 各状态的处理函数 */
typedef struct {
    State_t current;
    void (*on_enter[STATE_COUNT])(void);  // 进入某状态时执行
    void (*on_update[STATE_COUNT])(void); // 状态持续时执行
} FSM_t;

FSM_t fsm;

/* 各状态的处理函数 */
static void on_enter_idle(void)    { /* 初始化、等待启动 */ }
static void on_enter_running(void)  { /* 启动任务、开定时器 */ }
static void on_enter_paused(void)   { /* 停止任务、保存进度 */ }
static void on_enter_error(void)    { /* 报警、记录错误码 */ }

static void on_update_idle(void)    { /* 轮询启动条件 */ }
static void on_update_running(void) { /* 执行主任务 */ }
static void on_update_paused(void)  { /* 保持暂停，等待恢复 */ }
static void on_update_error(void)   { /* 等待复位 */ }

/* 初始化状态机 */
void fsm_init(void) {
    fsm.current = STATE_IDLE;
    fsm.on_enter[STATE_IDLE]    = on_enter_idle;
    fsm.on_enter[STATE_RUNNING] = on_enter_running;
    fsm.on_enter[STATE_PAUSED]  = on_enter_paused;
    fsm.on_enter[STATE_ERROR]   = on_enter_error;
    fsm.on_update[STATE_IDLE]    = on_update_idle;
    fsm.on_update[STATE_RUNNING] = on_update_running;
    fsm.on_update[STATE_PAUSED]  = on_update_paused;
    fsm.on_update[STATE_ERROR]   = on_update_error;
    fsm.on_enter[fsm.current]();  // 进入初始状态
}

/* 状态转移 */
void fsm_transition(State_t next) {
    if (next == fsm.current) return;
    fsm.on_enter[fsm.current] = NULL;  // 旧状态退出（可加清理）
    fsm.current = next;
    fsm.on_enter[fsm.current]();       // 新状态进入
}

/* 状态机主循环：每周期调用 */
void fsm_run(void) {
    fsm.on_update[fsm.current]();  // 当前状态持续处理
    // 这里可加状态转移判断，如检测到错误则 fsm_transition(STATE_ERROR)
}

/* ============ 2. 函数指针：回调机制 ============ */

/* 定义回调函数类型 */
typedef void (*Callback_t)(int value);

/* 注册回调 */
static Callback_t g_callback = NULL;

void register_callback(Callback_t cb) {
    g_callback = cb;
}

/* 触发回调 */
void trigger_event(int value) {
    if (g_callback) {
        g_callback(value);
    }
}

/* 用户实现的回调函数 */
void my_handler(int value) {
    // 处理事件，value 是事件携带的数据
    // 例如：收到传感器数据、定时器到点
}

/* ============ 3. 函数指针数组：多路分发 ============ */

/* 用函数指针数组做多路选择，比 switch 更灵活、可扩展 */
typedef int (*OpFunc_t)(int a, int b);

int add(int a, int b)  { return a + b; }
int sub(int a, int b)  { return a - b; }
int mul(int a, int b)  { return a * b; }

/* 函数指针数组 */
const OpFunc_t ops[] = { add, sub, mul };

int apply_op(int op_index, int a, int b) {
    if (op_index >= 0 && op_index < (int)(sizeof(ops)/sizeof(ops[0]))) {
        return ops[op_index](a, b);  // 通过指针调用
    }
    return 0;
}

/* ============ 主程序示例 ============ */
int main(void) {
    fsm_init();                          // 初始化状态机
    register_callback(my_handler);       // 注册回调

    // 主循环
    while (1) {
        fsm_run();                       // 状态机运行
        // 根据条件转移状态
        // fsm_transition(STATE_RUNNING);
        // trigger_event(some_value);     // 触发回调
    }
    return 0;
}
