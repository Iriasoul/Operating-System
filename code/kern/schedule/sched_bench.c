#ifdef SCHED_BENCH
#include <assert.h>
#include <default_sched.h>
#include <proc.h>
#include <stdio.h>
#include <string.h>

// Private PCBs, never linked into the kernel's process table or live queue.
#define JOBS 4
#define WEIGHTS 5
static struct proc_struct jobs[WEIGHTS];

static void
reset_jobs(void)
{
    memset(jobs, 0, sizeof(jobs));
    for (int i = 0; i < WEIGHTS; i++)
    {
        jobs[i].pid = i + 1;
        jobs[i].lab6_priority = 1;
        list_init(&jobs[i].run_link);
        skew_heap_init(&jobs[i].lab6_run_pool);
    }
}

static void
check_stride(void)
{
    struct run_queue rq = {0};
    struct sched_class *sc = &stride_sched_class;
    sc->init(&rq);
    reset_jobs();
    struct proc_struct *a = jobs, *b = jobs + 1;
    a->lab6_stride = 0xfffffff0U;
    a->lab6_priority = 0;
    a->time_slice = 2;
    b->lab6_stride = 0x10U;
    b->lab6_priority = ~0U;
    sc->enqueue(&rq, b);
    sc->enqueue(&rq, a);
    assert(a->time_slice == 2 && sc->pick_next(&rq) == a);
    assert(a->lab6_stride == 0x7fffffefU);
    sc->dequeue(&rq, a);
    assert(a->rq == NULL && a->lab6_run_pool.parent == NULL);
    sc->enqueue(&rq, a);
    assert(sc->pick_next(&rq) == b && b->lab6_stride == 0x11U);
    sc->dequeue(&rq, b);
    sc->dequeue(&rq, a);
    assert(sc->pick_next(&rq) == NULL && rq.proc_num == 0);
    a->waking = 1;
    sc->enqueue(&rq, a);
    assert(a->lab6_stride == 0x10U);
    sc->dequeue(&rq, a);
    cprintf("[bench] stride wrap, weights, wakeup and queue: PASS\n");
}

// Keep five tasks continuously runnable, with their weights set before dispatch.
static void
check_shares(struct sched_class *sc)
{
    struct run_queue rq = {0};
    sc->init(&rq);
    reset_jobs();
    for (int i = 0; i < WEIGHTS; i++)
    {
        jobs[i].lab6_priority = i + 1;
        sc->enqueue(&rq, &jobs[i]);
    }
    for (int n = 0; n < 1500; n++)
    {
        struct proc_struct *p = sc->pick_next(&rq);
        assert(p != NULL);
        sc->dequeue(&rq, p);
        p->runs++;
        for (int tick = 1; tick <= MAX_TIME_SLICE; tick++)
        {
            sc->proc_tick(&rq, p);
            assert(!!p->need_resched == (tick == MAX_TIME_SLICE));
        }
        p->need_resched = 0;
        sc->enqueue(&rq, p);
    }
    cprintf("[bench] 1500 slices %s:", sc->name);
    for (int i = 0; i < WEIGHTS; i++)
    {
        int target = sc == &default_sched_class ? 300 : (i + 1) * 100;
        assert(jobs[i].runs >= target - 1 && jobs[i].runs <= target + 1);
        cprintf(" %d", jobs[i].runs);
        sc->dequeue(&rq, &jobs[i]);
    }
    assert(rq.proc_num == 0 && sc->pick_next(&rq) == NULL);
    cprintf("\n");
}

struct workload
{
    const char *name;
    int arrival[JOBS], service[JOBS], weight[JOBS];
};

static const struct workload cases[] = {
    {"batch",  {0, 0, 0, 0}, {18, 2, 7, 1}, {1, 1, 1, 1}},
    {"late",   {0, 2, 4, 6}, {18, 2, 7, 1}, {1, 1, 1, 1}},
    {"weight", {0, 0, 0, 0}, {20, 20, 20, 20}, {1, 2, 3, 4}},
};

static void
measure(struct sched_class *sc, const struct workload *w)
{
    struct run_queue rq = {0};
    sc->init(&rq);
    reset_jobs();
    int left[JOBS], first[JOBS], finish[JOBS];
    for (int i = 0; i < JOBS; i++)
    {
        left[i] = w->service[i];
        first[i] = -1;
        jobs[i].lab6_priority = w->weight[i];
        jobs[i].burst_estimate = left[i];  // ideal SJF with known service times
    }

    struct proc_struct *running = NULL;
    int previous = 0, changes = 0, completed = 0;
    for (int t = 0; completed < JOBS; t++)
    {
        assert(t < 1000);
        for (int i = 0; i < JOBS; i++)
        {
            if (w->arrival[i] == t)
            {
                jobs[i].waking = 1;
                sc->enqueue(&rq, &jobs[i]);
                jobs[i].waking = 0;
            }
        }
        if (running != NULL && running->need_resched)
        {
            running->need_resched = 0;
            sc->enqueue(&rq, running);
            running = NULL;
        }
        if (running == NULL)
        {
            running = sc->pick_next(&rq);
            if (running == NULL)
            {
                assert(rq.proc_num == 0);
                continue;
            }
            sc->dequeue(&rq, running);
            assert(running->rq == NULL);
            running->runs++;
            changes += previous != 0 && previous != running->pid;
            previous = running->pid;
        }
        int i = running->pid - 1;
        if (first[i] < 0)
        {
            first[i] = t;
        }
        sc->proc_tick(&rq, running);
        if (--left[i] == 0)
        {
            finish[i] = t + 1;
            completed++;
            running = NULL;
        }
    }
    assert(rq.proc_num == 0 && sc->pick_next(&rq) == NULL);
    int response = 0, wait = 0, turnaround = 0;
    for (int i = 0; i < JOBS; i++)
    {
        int elapsed = finish[i] - w->arrival[i];
        assert(first[i] >= w->arrival[i] && elapsed >= w->service[i]);
        response += first[i] - w->arrival[i];
        wait += elapsed - w->service[i];
        turnaround += elapsed;
    }
    cprintf("%s %s  %d %d %d %d  %d/%d/%d/%d\n", w->name, sc->name,
            response, wait, turnaround, changes,
            finish[0], finish[1], finish[2], finish[3]);
}

void
sched_benchmark(void)
{
    struct sched_class *policies[] = {
        &fifo_sched_class, &sjf_sched_class, &default_sched_class,
        &stride_sched_class, &cfs_sched_class,
    };
    check_stride();
    check_shares(&default_sched_class);
    check_shares(&stride_sched_class);
    cprintf("[bench] case policy  sum_resp sum_wait sum_turn switches  finish(P1..P4)\n");
    for (int i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
    {
        for (int j = 0; j < sizeof(policies) / sizeof(policies[0]); j++)
        {
            measure(policies[j], &cases[i]);
        }
    }
    cprintf("[bench] completed\n");
}
#endif
