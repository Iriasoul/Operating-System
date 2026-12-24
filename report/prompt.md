# 小组实验提示词记录

本文件沿用课程的 `[PROMPT]`、`[RELY]`、`[GUARANTEE]`、`[SPECIFICATION]` 四段式结构，以下是全部的提示词：

## 提示词 1 进程控制块初始化

~~~~text
[PROMPT]

**任务**

完成 uCore Lab6 模块一的进程控制块初始化任务。你需要修改 code/kern/process/proc.c 中的 alloc_proc() 函数，使新创建的进程控制块具备进入 RR 和 Stride 调度框架所需的初始状态。修改后还需针对这部分进行验证，并最终如实报告结果。

**操作要求**

- 首先确认当前 Git 分支为 lab6；
- 必须在项目中修改实际文件，且工作要以实际代码为准；
- 定位 //lab6 function1-1 YOUR CODE update alloc_proc 标记对应的函数，在已有初始化逻辑基础上补充调度相关字段的初始化。
- 保留前序实验已经实现的功能、代码注释和实验标记。
- 仅修改本次任务涉及的 alloc_proc() 函数，不修改其他函数、头文件、测试文件及实验报告。
- 不执行 git add、git commit、git push 等操作。

[RELY]

1. code/kern/process/proc.h 中的 struct proc_struct 包含以下调度相关字段。

```c
struct run_queue *rq;
list_entry_t run_link;
int time_slice;
skew_heap_entry_t lab6_run_pool;
uint32_t lab6_stride;
uint32_t lab6_priority;
```

2. code/libs/list.h 提供双向循环链表节点初始化接口。

```c
static inline void list_init(list_entry_t *elm);
```

初始化后的独立链表节点，其 prev 和 next 均指向节点自身。

3. code/libs/skew_heap.h 提供斜堆节点初始化接口。

```c
static inline void skew_heap_init(skew_heap_entry_t *a);
```

斜堆节点包含以下成员。

```c
struct skew_heap_entry {
    struct skew_heap_entry *parent, *left, *right;
};
```

4. 当前 alloc_proc() 已使用 kmalloc() 分配进程控制块，并在分配成功后使用 memset() 清零整个结构体，随后完成前序实验的字段初始化。

5. 进程的运行队列管理和时间片分配均由后续调度框架及具体调度算法负责。

[GUARANTEE]

本次必须修改的接口为

```c
static struct proc_struct *alloc_proc(void);
```

该函数负责分配并初始化一个尚未投入运行的进程控制块。请保持函数签名、返回值语义及已有字段的初始化，仅补充 Lab6 新增调度字段的初始化。本次不需要新增辅助函数、全局变量、宏定义或公开接口。

[SPECIFICATION]

## alloc_proc

**Pre-Condition**

内核动态内存分配机制已经可用，struct proc_struct 已包含 Lab6 新增的调度字段。此时函数可能用于创建空闲进程、内核线程或普通用户进程，因此不能默认当前进程已经存在，也不能依赖具体的调度算法。

**Post-Condition**

函数返回时，新分配的进程控制块应具有完整、确定的初始状态，能够被后续进程创建流程安全使用。

**Case 1 — 内存分配成功**

成功则返回有效的进程控制块指针。还需要保留原有的 PROC_UNINIT 状态以及前序实验的全部初始化结果。当前进程尚未归属于任何运行队列，rq 为空，run_link 处于合法的独立双向循环链表节点状态；剩余时间片 time_slice 为 0，等待调度器在首次入队时进行分配。

lab6_run_pool 也应处于独立斜堆节点状态，其父节点和左右子节点指针均为空。此外还需注意，初始 lab6_stride 应为 0，初始 lab6_priority 取 1，以便后续 Stride 调度计算步长时用到优先级作为除数。

**Case 2 — 内存分配失败**

失败则返回 NULL。不要访问未成功分配的进程控制块，也不要改变任何已有进程及调度器的状态。

**Requirements**

- 使用工程已有的数据结构初始化接口，保证链表节点和斜堆节点满足各自的数据结构约束。
- 调度字段的初始化应具有明确的代码表达，便于区分不同字段的初始化语义。
- 不额外分配内存。
- 不提前将进程加入运行队列。
- 不调用调度算法的入队、出队或进程选择接口。
- 不改变进程状态、进程数量及全局运行队列。
- 不依赖 RR 或 Stride 中的具体实现细节。
- 不通过修改其他尚未完成的实验模块来解决编译或链接问题。

完成后，在仓库目录通过 WSL 验证目标文件能否独立编译。同时执行 git diff --check，检查修改是否存在格式问题。

最后简要汇报修改位置、各字段初始化结果、编译结果及尚未验证的内容。
~~~~


## 提示词 2 时钟中断处理

~~~~text
[PROMPT]

**任务**

完成 uCore Lab6 模块一的时钟中断处理更新任务。你需要修改 code/kern/trap/trap.c 中的 interrupt_handler() 函数，将时钟中断接入当前的调度器框架，使后续实现的 RR 和 Stride 调度算法能够根据时钟节拍管理进程的时间片。修改后还需针对这部分进行验证，并最终如实报告结果。

**操作要求**

- 首先确认当前 Git 分支为 lab6。
- 必须在项目中修改实际文件，且工作要以实际代码为准。
- 定位 //lab6 function1-2 YOUR CODE update interrupt_handler 标记对应的函数，在已有时钟中断处理逻辑的基础上完成修改。
- 保留前序实验已经实现的功能、代码注释和实验标记。
- 仅修改 interrupt_handler() 中的 IRQ_S_TIMER 分支，不修改其他中断分支、异常处理函数、调度器代码、测试文件及实验报告。
- 保留工作区中上一轮已经完成的修改。
- 不执行 git add、git commit、git push 等操作。

[RELY]

1. code/kern/driver/clock.h 中提供了时钟计数变量和设置下一次时钟事件的接口。

```c
extern volatile size_t ticks;

void clock_set_next_event(void);
```

其中 ticks 用于记录系统已经发生的时钟节拍数，clock_set_next_event() 用于设置下一次时钟中断。

2. code/kern/process/proc.h 中声明了当前进程和空闲进程等全局变量。

```c
extern struct proc_struct *idleproc, *initproc, *current;
```

struct proc_struct 中包含以下与时间片调度有关的字段。

```c
volatile bool need_resched;
int time_slice;
```

3. code/kern/schedule/sched.h 提供了统一的时钟节拍处理接口。

```c
void sched_class_proc_tick(struct proc_struct *proc);
```

目前该接口已经在 sched.c 中实现。对于普通进程，会调用当前调度类的 proc_tick 接口处理时钟节拍。对于空闲进程，则会直接设置其 need_resched 标志。

4. 当前 interrupt_handler() 中已经通过 interrupt_reason(tf->cause) 获取中断原因，并通过 switch 语句分别处理各种中断。本次涉及的时钟中断对应 IRQ_S_TIMER 分支。

5. 当前 trap.c 中的 trap() 函数已经包含了返回用户态前检查 need_resched 标志并根据进程状态执行 schedule() 的逻辑。此外，proc.c 中的 cpu_idle() 也会根据空闲进程的 need_resched 标志进行调度。

[GUARANTEE]

本次必须修改的接口为

```c
void interrupt_handler(struct trapframe *tf);
```

该函数负责根据中断原因完成相应的中断处理。请保持函数签名及原有的中断分发逻辑，仅更新时钟中断的处理方式，使其能够通过统一的调度接口将时钟节拍传递给调度器。

本次不需要新增辅助函数、全局变量、宏定义或公开接口。

[SPECIFICATION]

## interrupt_handler

**Pre-Condition**

内核已经完成中断相关的初始化，tf 指向有效的中断现场，其中包含本次中断的原因及发生中断时的处理器状态。

对于时钟中断，需要考虑当前进程可能为普通进程、空闲进程，也可能出现 current 为空的情况。

**Post-Condition**

函数返回时，本次中断已经得到正确处理。若发生的是 IRQ_S_TIMER 中断，则下一次时钟事件已经设置，系统时钟计数完成更新，并在当前进程有效的情况下完成本次时钟节拍的传递。

**Case 1 — 发生时钟中断且当前进程有效**

首先设置下一次时钟事件，并将 ticks 增加 1，保证系统时钟能够持续运行。

考虑到 Lab6 引入了时间片机制，进程在一次时钟中断后可能仍有剩余的时间片，因此需要调整原来每次用户态时钟中断都直接将 need_resched 置为 1 的处理方式。

当 current 有效时，通过 sched_class_proc_tick(current) 将本次时钟节拍交给调度框架，由调度框架及具体的调度算法决定如何更新时间片和重新调度标志。

这里还需要注意，无论中断发生在用户态还是内核态，都应在当前进程有效时传递时钟节拍。若当前进程为空闲进程，也应交由上述接口统一处理。

**Case 2 — 发生时钟中断但当前进程为空**

此时仍然需要设置下一次时钟事件，并正常更新 ticks，避免影响系统时钟的运行。但不要访问当前进程的任何字段，也不要调用需要有效进程指针的调度接口。

**Case 3 — 发生其他类型的中断**

保持原有的中断处理逻辑，不额外更新 ticks，也不要调用调度器的时钟节拍处理接口。

**Requirements**

- 每次处理 IRQ_S_TIMER 中断时，只设置一次下一时钟事件，且 ticks 只增加 1。
- 当前进程有效时，每次时钟中断只向调度框架传递一次时钟节拍。
- 不在 interrupt_handler() 中直接修改进程的 time_slice 或 need_resched。
- 不在中断处理函数中直接调用 schedule() 或执行进程切换。
- 不在中断处理函数中实现 RR 或 Stride 的具体调度逻辑。
- 保持现有 trap() 函数中返回用户态前的调度检查逻辑不变。
- 不通过修改其他尚未完成的实验模块来解决编译或链接问题。

完成后，在仓库目录通过 WSL 验证 trap.o 能否独立编译。同时执行 git diff --check，检查修改是否存在格式问题。

最后简要汇报修改位置、时钟中断处理逻辑的变化、编译结果及尚未验证的内容，并结合现有代码说明时钟节拍的处理与实际进程调度分别在何处完成。
~~~~


## 提示词 3 Round Robin 调度算法

~~~~text
[PROMPT]

**任务**

完成 uCore Lab6 模块二的 Round Robin（RR）调度算法。你需要在 code/kern/schedule/default_sched.c 中实现 RR 调度器，并将其接入现有的调度框架，使可以运行的进程能够按照进入运行队列的先后顺序轮流获得 CPU 时间。修改后还需针对本次实现进行编译和运行验证，并最终如实报告结果。

**操作要求**

- 首先确认当前 Git 分支为 lab6。
- 必须在项目中修改实际文件，且工作要以实际代码为准。
- 定位 //lab6 function2 YOUR CODE 标记，在该位置完成 RR 调度模块的实现。
- 保留已有的头文件引用、代码注释和实验标记。
- 仅修改 code/kern/schedule/default_sched.c，不修改调度框架、其他调度算法、头文件、测试文件及实验报告。
- 不执行 git add、git commit、git push 等操作。

[RELY]

1. code/kern/schedule/sched.h 中定义了调度类及运行队列结构体。

```c
struct sched_class
{
    const char *name;
    void (*init)(struct run_queue *rq);
    void (*enqueue)(struct run_queue *rq, struct proc_struct *proc);
    void (*dequeue)(struct run_queue *rq, struct proc_struct *proc);
    struct proc_struct *(*pick_next)(struct run_queue *rq);
    void (*proc_tick)(struct run_queue *rq, struct proc_struct *proc);
};
```

```c
struct run_queue
{
    list_entry_t run_list;
    unsigned int proc_num;
    int max_time_slice;
    skew_heap_entry_t *lab6_run_pool;
};
```

其中系统默认的最大时间片为

```c
#define MAX_TIME_SLICE 5
```

RR 调度器使用 run_list 维护可运行进程，proc_num 记录当前运行队列中的进程数量，max_time_slice 表示进程一次能够获得的最大时间片。

2. code/kern/process/proc.h 中的 struct proc_struct 包含以下与 RR 调度有关的字段。

```c
volatile bool need_resched;
struct run_queue *rq;
list_entry_t run_link;
int time_slice;
```

在此前完成的 alloc_proc() 中，新建进程的 rq 已初始化为 NULL，run_link 已初始化为独立的双向循环链表节点，time_slice 初始值为 0。

该头文件还提供了由链表节点获取其所属进程控制块的宏。

```c
#define le2proc(le, member) \
    to_struct((le), struct proc_struct, member)
```

3. code/libs/list.h 提供了以下双向循环链表操作接口。

```c
static inline void list_init(list_entry_t *elm);

static inline void list_add_before(
    list_entry_t *listelm, list_entry_t *elm);

static inline void list_del_init(list_entry_t *listelm);

static inline bool list_empty(list_entry_t *list);

static inline list_entry_t *list_next(list_entry_t *listelm);
```

其中 list_add_before() 将节点插入指定节点之前，list_del_init() 在移除节点的同时将其重新初始化为独立节点。

4. code/kern/schedule/sched.c 中已经实现了通用调度框架。

sched_init() 当前选择 default_sched_class 作为调度类，并通过其 init 接口初始化运行队列。

wakeup_proc() 负责将被唤醒的进程设置为可运行状态，并在满足条件时调用调度类的 enqueue 接口。

schedule() 在当前进程仍处于可运行状态时将其重新入队，随后通过 pick_next 接口选择下一个进程，并在选择成功后调用 dequeue 接口将其移出运行队列。若没有可运行进程，则由调度框架选择 idleproc。

5. 此前已经在 interrupt_handler() 中完成时钟中断处理的更新。每次时钟中断发生时，如果当前进程有效，则会调用以下接口。

```c
void sched_class_proc_tick(struct proc_struct *proc);
```

对于普通进程，该函数会进一步调用当前调度类的 proc_tick 接口。空闲进程的时钟节拍处理及入队限制已经由调度框架负责。

6. code/kern/schedule/default_sched.h 中已经声明了 RR 调度类对象。

```c
extern struct sched_class default_sched_class;
```

工程还提供了 assert() 机制，可以用于检查运行队列和进程节点应当满足的条件。

[GUARANTEE]

本次需要实现以下五个函数。

```c
static void RR_init(struct run_queue *rq);

static void RR_enqueue(struct run_queue *rq,
                       struct proc_struct *proc);

static void RR_dequeue(struct run_queue *rq,
                       struct proc_struct *proc);

static struct proc_struct *RR_pick_next(struct run_queue *rq);

static void RR_proc_tick(struct run_queue *rq,
                         struct proc_struct *proc);
```

上述函数分别负责运行队列初始化、进程入队、进程出队、下一进程选择以及时钟节拍处理。

此外，还需要在当前文件中定义以下调度类对象。

```c
struct sched_class default_sched_class;
```

调度类名称为 "RR_scheduler"，其余五个函数指针分别绑定相应的 RR 调度接口，使现有的调度框架能够直接使用本次实现。

请保持上述函数签名和调度类对象名称不变，不要引入额外的全局变量、运行队列或公开接口。

[SPECIFICATION]

## RR_init

**Pre-Condition**

rq 指向有效的运行队列结构体，当前尚未使用该运行队列管理任何进程。

考虑到该函数既可能由 sched_init() 调用，也可能在单独测试调度器时直接调用，因此不能默认运行队列中的各个字段已经完成初始化。

**Post-Condition**

函数返回后，run_list 应为合法的空双向循环链表，proc_num 为 0，max_time_slice 为 MAX_TIME_SLICE。此时运行队列应能够直接用于后续的进程入队和调度操作。

**Requirements**

- 使用已有的链表初始化接口。
- 不依赖全局运行队列或当前进程。
- 不额外分配内存。

## RR_enqueue

**Pre-Condition**

rq 指向已经完成初始化的运行队列，proc 指向需要加入该队列的进程控制块。正常情况下，该进程尚未加入其他运行队列，run_link 处于独立节点状态。

**Post-Condition**

函数返回后，proc 应位于运行队列的队尾，其 rq 指向当前运行队列，队列中的进程数量增加 1。同时，该进程应具有合法的剩余时间片。

**Case 1 — 进程尚未获得时间片或时间片已经耗尽**

新建进程的初始时间片为 0，而已经用完时间片的进程在重新参与调度时也需要获得新的时间片。

因此，当 time_slice 小于等于 0，或者超过当前运行队列允许的最大时间片时，应将其调整为 rq->max_time_slice。

**Case 2 — 进程仍有有效的剩余时间片**

进程可能在时间片尚未耗尽时主动让出 CPU，或者由于其他原因暂时停止运行。

当该进程重新入队时，如果剩余时间片仍然有效，则保留原有的 time_slice，避免进程通过反复让出 CPU 获得额外的时间片。

**Case 3 — 进程已经处于运行队列中**

同一个进程的 run_link 不能被重复插入运行队列。请利用已有的断言机制检查入队条件，避免重复入队导致链表结构损坏或进程数量统计错误。

**Requirements**

- 按照先进先出的顺序组织运行队列，新加入的进程应位于队尾。
- 使用进程控制块中的 run_link 维护运行队列，不使用全局进程链表对应的 list_link。
- 保持 run_link、rq 和 proc_num 的状态一致。
- 不改变其他进程的相对顺序及剩余时间片。
- 不在入队过程中执行进程切换。

## RR_dequeue

**Pre-Condition**

rq 指向已经完成初始化的运行队列，proc 指向需要从该队列中移除的进程。正常情况下，该进程属于当前运行队列，且队列中的进程数量大于 0。

**Post-Condition**

函数返回后，proc 已经从指定运行队列中移除，其 run_link 恢复为独立链表节点，rq 字段恢复为 NULL，运行队列中的进程数量减少 1。

**Case 1 — 运行队列中存在多个进程**

移除指定进程后，应保持其余进程之间的相对顺序不变，并保证双向循环链表仍然完整。

**Case 2 — 移除运行队列中的最后一个进程**

移除后，运行队列应恢复为空队列，proc_num 为 0，后续仍然能够正常进行入队操作。

**Requirements**

- 使用断言检查进程所属队列及链表节点状态，避免重复出队或从错误的队列中移除进程。
- 避免 proc_num 发生下溢。
- 不修改被移除进程的剩余时间片。
- 不释放进程控制块，也不改变进程的运行状态。

## RR_pick_next

**Pre-Condition**

rq 指向已经完成初始化的运行队列，其中可能包含一个或多个进程，也可能为空。

**Post-Condition**

函数应根据当前运行队列的状态，返回下一个应当获得 CPU 的进程控制块指针。选择过程不改变运行队列及其中任何进程的状态。

**Case 1 — 运行队列非空**

按照 RR 调度规则，返回当前位于队首的进程。

由于 schedule() 在获得下一进程后还会单独调用 dequeue 接口，因此本函数只负责选择进程，不提前将其从运行队列中移除。

**Case 2 — 运行队列为空**

返回 NULL，由现有调度框架负责后续空闲进程的选择。

**Requirements**

- 使用已有的链表操作接口及 le2proc() 获取对应的进程控制块。
- 不遍历整个运行队列。
- 不修改 proc_num、进程所属队列及时间片。
- 不直接返回 idleproc。

## RR_proc_tick

**Pre-Condition**

rq 指向当前运行队列，proc 指向本次时钟节拍所对应的进程。

需要注意，正在运行的进程通常已经被调度框架从运行队列中移除，因此不能依赖其 run_link 仍然位于运行队列中，也不能要求 proc->rq 一定等于 rq。

**Post-Condition**

每次调用至多消耗一个单位的剩余时间片。当进程时间片耗尽时，设置 need_resched 标志，使调度框架能够在适当的时机重新进行调度。

**Case 1 — 当前进程仍有剩余时间片**

当 time_slice 大于 0 时，将剩余时间片减少 1。如果减少后仍有剩余时间片，则无需额外发起重新调度，也不要清除此前可能已经设置的 need_resched 标志。

**Case 2 — 当前进程的时间片恰好耗尽**

如果本次时钟节拍使 time_slice 从 1 减少至 0，则将 need_resched 设置为 1。

此时进程的新时间片应当在后续重新入队时进行分配。

**Case 3 — 当前进程的时间片已经为 0**

不再继续减少时间片，避免产生负数，同时保证进程处于需要重新调度的状态。

**Requirements**

- 每次调用最多减少一个单位的时间片。
- 不在本函数中重新分配时间片。
- 不直接调用 schedule() 或 proc_run()。
- 不在时钟节拍处理过程中执行进程的入队和出队操作。
- 不根据进程优先级改变时间片的消耗方式。

## 整体要求与验证

RR 调度器的入队、出队、选择下一进程以及时钟节拍处理均应能够在常数时间内完成。各接口只负责自身对应的调度操作，进程状态管理、中断保护及实际的上下文切换继续由已有框架负责。

完成后，通过 WSL 在项目的 code 目录下进行编译和运行验证。

- 检查 RR 调度模块能否正常编译，完整内核能否成功链接。
- 使用 make qemu 启动系统，确认实际启用的调度类为 RR_scheduler，并观察现有 priority 用户程序的运行结果及内核最终的内存检查结果。
- 尝试执行 make grade，如实记录执行结果。
- 针对空队列、多个进程的轮转顺序、进程出队后的节点状态、剩余时间片保留及时间片耗尽等情况进行必要的验证。如需额外编写测试代码，请在仓库外的临时目录中进行，不要将测试代码写入项目。
- 执行 git diff --check，检查修改是否存在格式问题。

目前 Stride 调度算法尚未实现，而项目的评分程序可能同时引用两种调度算法。如果完整评分因此受到影响，请根据实际错误信息说明原因，不要提前实现 Stride，也不要修改评分脚本或添加占位实现来绕过测试。

最后简要汇报修改位置、五个调度接口的实现情况、编译结果、QEMU 运行结果、测试结果及尚未验证的内容。
~~~~

以下为本轮开发按同一格式整理的可复现提示词。前三份保留原始任务中的定位标记，提交源码已将这些标记中的学号占位符替换为对应成员学号。

## 提示词 4 Stride 调度算法

~~~~text
[PROMPT]

在 lab6 分支完成模块三。阅读 code/kern/schedule 中的调度器框架、RR 实现、code/libs/skew_heap.h 和 code/user/priority.c。在 default_sched_stride.c 的 function3 标记下实现 Stride，将 sched_init 的默认选择切换为 stride_sched_class。保留 RR，两个调度类都要能独立接受评分测试。为切换算法提供编译选项，保持未指定选项时的默认行为。

[RELY]

1. 内核单 hart，框架在关中断后访问就绪队列。schedule 会先把仍可运行的当前进程重新入队，再依次调用 pick_next、dequeue，最后才可能 proc_run。
2. 运行队列的 lab6_run_pool 是堆根指针，进程中的同名字段是内嵌节点。可用 le2proc 还原 PCB。skew_heap_insert 和 skew_heap_remove 都返回新的根指针。
3. lab6_stride 与 lab6_priority 都是 uint32_t。MAX_TIME_SLICE 为 5。调度框架单独处理 idleproc。
4. 评分程序会直接初始化局部队列和模拟 PCB，不能依赖实际运行队列已经存在。

[GUARANTEE]

实现 proc_stride_comp_f、stride_init、stride_enqueue、stride_dequeue、stride_pick_next、stride_proc_tick，并导出名称为 stride_scheduler 的 stride_sched_class。不得修改课程评分脚本、注入测试和原始 priority.c。保留 Lab6 注释，function3 使用 2410668。

[SPECIFICATION]

1. 比较时先做 32 位无符号减法，再将差解释为 int32_t。按负、零、正三种情况返回 -1、0、1，同值时按 PID 打破平局。说明半个计数空间的限制。
2. 初始化空链表、空堆、数量、最大时间片及唤醒基准。记录最近一次取出的最小 stride 加步长前的数值。新建或从睡眠唤醒时从该基准开始，正常抢占后的重新入队要保留已累加的值。框架只传递唤醒事件，把具体计费规则留在调度类。
3. 入队断言未归属其他队列，保留有效剩余时间片，修正非正或超上限值。出队断言归属和数量，清空已移除节点的关联。每次插入、移除都同步堆根、rq 和 proc_num。
4. 空队列返回 NULL。非空时选中堆根，仅对该进程累加一次步长。BIG_STRIDE 取 0x7fffffffU，零权重按 1，除法结果为零时最少前进 1。由框架紧接着移除根节点。
5. 正时间片每 tick 减一，用尽时设置 need_resched。不能在调度类里自行切换进程。
6. 分别以 RR 和 Stride 运行 make grade 和 QEMU。核对实际调度类、各子进程 acc、调度结果与内存检查。用接近回绕点的两个键值、零权重、极大权重和长时连续就绪用例验证结果。区分时间片计数和用户程序的忙循环计数。
~~~~

## 提示词 5 FIFO 与 SJF 对比实验

~~~~text
[PROMPT]

在 ucore 现有调度类框架下完成 Challenge 1。新增非抢占 FIFO 和 SJF，提供 SCHED=fifo、SCHED=sjf、SCHED=rr、SCHED=stride 的构建选择。单独设计可重复的定量实验并比较算法，不改评分脚本。

[RELY]

五个接口定义见 sched.h。RR 已实现循环保序链表、出队和取队首操作。进程主动 yield、阻塞和退出仍由框架处理。进程创建时 alloc_proc 将 PCB 清零，runs 在选中进程后递增。

[GUARANTEE]

正常构建不运行专项测试。BENCH=1 时使用独立的运行队列与模拟进程调用实际调度类，不能改变系统进程、全局队列或时钟。切换构建参数后应重新编译受影响文件，连续切换不用手动清理旧对象。

[SPECIFICATION]

1. FIFO 使用尾插、头取。SJF 按预计 CPU 突发时间升序排列，相同值维持到达顺序。两者都不能因时间片用完而抢占。真实进程初次估计采用默认时间片，以后取上次估计与实测突发长度的等权平均并向上取整，最小样本为 1 tick。
2. 设四个进程，测试同时到达的长短混合任务、错峰到达的相同任务、同长度不同权重的任务。明确 SJF 的对比实验允许预先给出准确长度。固定同一时刻事件次序，让每种策略面对相同输入。
3. 逐 tick 模拟到达、入队、选取、出队、运行、抢占和结束，输出首次响应、等待、周转的总和、进程切换次数和每个完成时刻。检查任务完成、无残留队列节点，给出平均数的换算方法。
4. 另用五个持续就绪进程验证 RR 与 Stride 共 1500 个完整时间片的分配，逐 tick 检查抢占时机。用真实 QEMU 启动各策略，区分模拟指标与真实输出，解释长任务阻塞短任务和预测偏差。
~~~~

## 提示词 6 简化 CFS

~~~~text
[PROMPT]

完成 Challenge 2 的教学版 CFS。沿用现有五项调度接口和对比实验，支持 make qemu SCHED=cfs。说明实现范围以及单 hart 环境下的限制。

[RELY]

进程优先级用作正权重。就绪队列可复用双向链表，当前进程已从队列移除。每次时钟中断经框架向当前调度类传递 tick。

[GUARANTEE]

保持 Stride 为默认策略。以 64 位无符号数记录虚拟运行时间，避免内核浮点运算。不能改动 RR、Stride 的计费方式和评分路径。

[SPECIFICATION]

按 vruntime 从小到大稳定插入，取队首运行。记录最小虚拟运行时间，新进程和长睡眠进程的起点不得落后此基准。每个 tick 给当前进程累加 2^32 / max(1, weight)。若队首已追平或落后于当前进程的虚拟时间，则请求重新调度，空队列继续运行。用 priority 和三组固定负载核对份额、响应与切换次数。说明有序链表的代价及与完整内核调度器的差异。
~~~~
