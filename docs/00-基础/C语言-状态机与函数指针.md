# C语言 - 状态机与函数指针

> 对应培养计划：高级程序语言设计
> 代码示例：`../code/c_lang/c_state_machine_callback.c`

## 核心原理

学校教 C 语言，讲到函数、循环就停了。但嵌入式程序是**长期运行、多状态、要响应事件**的，靠 `if-else` 堆逻辑会越写越乱。**状态机**和**函数指针**是嵌入式 C 的两大进阶武器，让程序结构清晰、可扩展、易维护。

### 1. 有限状态机（FSM）：用状态组织逻辑

**问题**：一个设备有空闲、运行、暂停、出错等状态，每个状态下行为不同，还要响应事件转移。用一堆 `if` 判断状态，逻辑会纠缠。

**思路**：把程序拆成若干**状态**，每个状态有：
- **进入时做什么**（`on_enter`）
- **持续时做什么**（`on_update`）
- **什么条件下转移到哪个状态**

**推导**：状态机的核心是**状态 + 转移**。程序主循环每周期调用当前状态的 `on_update`，检测到事件时调用 `transition` 切换状态。这样逻辑是**按状态划分**，不是按事件堆 `if`，结构清晰。

```c
typedef enum { STATE_IDLE, STATE_RUNNING, STATE_PAUSED, STATE_ERROR } State_t;

typedef struct {
    State_t current;
    void (*on_enter[STATE_COUNT])(void);  // 进入状态执行
    void (*on_update[STATE_COUNT])(void); // 持续执行
} FSM_t;

void fsm_transition(State_t next) {
    fsm.current = next;
    fsm.on_enter[fsm.current]();  // 进入新状态
}

void fsm_run(void) {
    fsm.on_update[fsm.current]();  // 当前状态持续处理
}
```

**为什么比 `if-else` 好**：状态转移集中管理，新增状态只需加一个枚举值和两个函数，不用改满屏的 `if`。

### 2. 函数指针：回调机制

**问题**：某个事件发生时（传感器到点、定时器中断），需要执行一段**用户自定义**的处理，但主程序不知道具体是哪段代码。

**思路**：用**函数指针**注册回调，事件发生时通过指针调用。

```c
typedef void (*Callback_t)(int value);
static Callback_t g_callback = NULL;

void register_callback(Callback_t cb) { g_callback = cb; }
void trigger_event(int value) {
    if (g_callback) g_callback(value);  // 通过指针调用
}
```

**推导**：函数名本质是地址，函数指针存的就是函数入口地址。把函数指针存起来，就能在运行时动态调用不同的函数——这就是**回调**。嵌入式里中断服务程序、事件通知都用这个。

### 3. 函数指针数组：多路分发

用函数指针数组替代 `switch`，更灵活、可扩展：

```c
typedef int (*OpFunc_t)(int a, int b);
const OpFunc_t ops[] = { add, sub, mul };

int apply_op(int idx, int a, int b) {
    return ops[idx](a, b);  // 通过数组索引调用
}
```

**推导**：数组存函数地址，按索引取出来调用。新增操作只需往数组加一项，不用改 `switch` 的每个分支。

## 代码/示例

完整示例见 `../code/c_lang/c_state_machine_callback.c`，涵盖：
- 状态机完整实现（枚举、结构体、初始化、转移、主循环）
- 回调注册与触发
- 函数指针数组多路分发

## 常见坑与调试

1. **状态机死循环**：`on_update` 里没有转移判断，状态一直不变。**要在 `on_update` 里检测条件、调用 `transition`。**
2. **回调未注册就触发**：`g_callback` 是 NULL，触发时判断了 `if(g_callback)` 才安全，**没注册时触发不会崩，但也没效果。**
3. **函数指针类型不匹配**：注册的回调类型和实际函数签名不一致，可能运行错乱。**typedef 统一类型，注册时检查。**
4. **状态转移漏清理**：离开旧状态没做清理（关定时器、释放资源），残留状态导致异常。**`transition` 里先做旧状态清理。**
5. **函数指针数组越界**：索引超过数组大小，访问非法内存。**用 `sizeof/sizeof` 算长度，调用前判边界。**

## 关联知识点

- **C语言-嵌入式C基础**（上一篇）：指针、结构体是状态机和函数指针的基础
- **STM32 中断系统**：中断里用回调通知主程序，是函数指针的典型应用
- **STM32 外设驱动**：很多驱动用状态机组织（如串口不定长接收）
- **项目-分拣流水线**：控制逻辑用状态机组织（检测→识别→分拣→复位）

## 学习建议

1. 先理解状态机：画状态转移图，再写代码
2. 动手写一个简单状态机：控制一个 LED，有空闲、闪烁、常亮三个状态
3. 用回调处理一个事件：定时器到点触发回调
4. 这两个是 STM32 驱动和项目控制逻辑的基础，后面每个项目都会用到
