#include <assert.h>
#include <default_sched.h>
#include <proc.h>

// Lab6 Challenges 1 and 2: stable queues, with ties resolved by arrival order.
static void
queue_init(struct run_queue *rq)
{
    default_sched_class.init(rq);
    rq->min_vruntime = 0;
}

static struct proc_struct *
queue_front(struct run_queue *rq)
{
    return default_sched_class.pick_next(rq);
}

static void
queue_remove(struct run_queue *rq, struct proc_struct *p)
{
    default_sched_class.dequeue(rq, p);
}

static void
fifo_enqueue(struct run_queue *rq, struct proc_struct *p)
{
    default_sched_class.enqueue(rq, p);
}

static void
fifo_tick(struct run_queue *rq, struct proc_struct *p)
{
    // Run until block, exit or voluntary yield.
}

static void
ordered_enqueue(struct run_queue *rq, struct proc_struct *p, bool by_vruntime)
{
    assert(p->rq == NULL && list_empty(&p->run_link));
    list_entry_t *pos = list_next(&rq->run_list);
    while (pos != &rq->run_list)
    {
        struct proc_struct *other = le2proc(pos, run_link);
        if (by_vruntime ? p->vruntime < other->vruntime
                        : p->burst_estimate < other->burst_estimate)
        {
            break;
        }
        pos = list_next(pos);
    }
    list_add_before(pos, &p->run_link);
    p->rq = rq;
    rq->proc_num++;
}

static void
sjf_enqueue(struct run_queue *rq, struct proc_struct *p)
{
    if (p->burst_estimate == 0)
    {
        p->burst_estimate = rq->max_time_slice;
    }
    if (p->runs > 0)
    {
        // Give the last burst and the previous prediction equal weight.
        uint64_t sample = p->burst_ticks ? p->burst_ticks : 1;
        p->burst_estimate = (p->burst_estimate + sample + 1) / 2;
    }
    p->burst_ticks = 0;
    ordered_enqueue(rq, p, 0);
}

static void
sjf_tick(struct run_queue *rq, struct proc_struct *p)
{
    if (p->burst_ticks < ~0U)
    {
        p->burst_ticks++;
    }
}

static void
cfs_enqueue(struct run_queue *rq, struct proc_struct *p)
{
    if (p->vruntime < rq->min_vruntime)
    {
        p->vruntime = rq->min_vruntime;
    }
    ordered_enqueue(rq, p, 1);
}

static struct proc_struct *
cfs_pick_next(struct run_queue *rq)
{
    struct proc_struct *p = queue_front(rq);
    if (p != NULL)
    {
        rq->min_vruntime = p->vruntime;
    }
    return p;
}

static void
cfs_tick(struct run_queue *rq, struct proc_struct *p)
{
    uint32_t weight = p->lab6_priority ? p->lab6_priority : 1;
    p->vruntime += (1ULL << 32) / weight;
    struct proc_struct *first = queue_front(rq);
    if (first != NULL && first->vruntime <= p->vruntime)
    {
        rq->min_vruntime = first->vruntime;
        p->need_resched = 1;
    }
    else
    {
        rq->min_vruntime = p->vruntime;
    }
}

struct sched_class fifo_sched_class = {
    .name = "FIFO", .init = queue_init, .enqueue = fifo_enqueue,
    .dequeue = queue_remove, .pick_next = queue_front, .proc_tick = fifo_tick,
};

struct sched_class sjf_sched_class = {
    .name = "SJF", .init = queue_init, .enqueue = sjf_enqueue,
    .dequeue = queue_remove, .pick_next = queue_front, .proc_tick = sjf_tick,
};

struct sched_class cfs_sched_class = {
    .name = "CFS", .init = queue_init, .enqueue = cfs_enqueue,
    .dequeue = queue_remove, .pick_next = cfs_pick_next, .proc_tick = cfs_tick,
};
