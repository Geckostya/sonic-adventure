/* vibration, src/vmu/vibration.c: the first ready socket of a pad (in the
 * US release through its pad map), the demo and the skip that stop it,
 * power, freq and time clamped with 1 and -1 pushed to 2, the stop time,
 * the fade's span and inc, and the task that starts the shake on its second
 * step and frees what it allocated, or never when an allocation fails.
 * vibration.h asks for a fade's power not to be 0, which span divides by,
 * so no case passes it */
#include "check.h"

#include <string.h>

#include "vmu/vibration.c"

/* ---- the fakes ------------------------------------------------------------ */

static struct task tasks[4];
static struct vibration_extra extras[4];
static int task_count;
static Bool task_fails;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    struct task *task;

    CHECK_INT(flags, TASK_EXTRA);
    CHECK_INT(level, 0);
    CHECK(step == vibration_step);
    if (task_fails) {
        return NULL;
    }
    task = &tasks[task_count & 3];
    memset(task, 0, sizeof *task);
    memset(&extras[task_count & 3], 0, sizeof extras[0]);
    task->extra = &extras[task_count++ & 3];
    task->step = step;
    return task;
}

static struct task *destroyed;
static int destroys;

void task_destroy(struct task *task)
{
    destroyed = task;
    destroys++;
}

static PDS_VIBPARAM params[4];
static int param_count;
static Bool heap_fails;

void *heap_alloc(int size)
{
    CHECK_INT(size, sizeof(PDS_VIBPARAM));
    if (heap_fails) {
        return NULL;
    }
    memset(&params[param_count & 3], 0x5a, sizeof params[0]);
    return &params[param_count++ & 3];
}

/* a bit for each ready port's number */
#define BIT(port) (1U << (port))
static Uint32 ready_ports;

Sint32 pdVibMxIsReady(Uint32 port)
{
    CHECK(port < 32);
    return (ready_ports >> port) & 1;
}

static Uint32 stop_port;
static Uint32 stop_time = 0xdead;

Sint32 pdVibMxSetStopTime(Uint32 port, Uint32 time)
{
    stop_port = port;
    stop_time = time;
    return 0;
}

static Uint32 started_port;
static PDS_VIBPARAM started;
static int starts;

Sint32 pdVibMxStart(Uint32 port, const PDS_VIBPARAM *param)
{
    started_port = port;
    started = *param;
    starts++;
    return 0;
}

/* each pad maps to itself in the US release */
static void map_pads(void)
{
#ifdef SA_US
    int i;

    for (i = 0; i < 4; i++) {
        us_pad_map_8c754e9c[i] = i;
    }
#endif
}

/* the vibration queued last, started through its two steps */
static PDS_VIBPARAM *run_queued(void)
{
    struct task *task = &tasks[(task_count - 1) & 3];

    task->step(task);
    task->step(task);
    return task->force;
}

/* ---- the sockets ----------------------------------------------------------- */

TEST(the_first_ready_socket_of_each_pad)
{
    static const Uint32 sockets[4][2] = {
        {PDD_PORT_A1, PDD_PORT_A2}, {PDD_PORT_B1, PDD_PORT_B2},
        {PDD_PORT_C1, PDD_PORT_C2}, {PDD_PORT_D1, PDD_PORT_D2}};
    int pad;

    map_pads();
    for (pad = 0; pad < 4; pad++) {
        ready_ports = BIT(sockets[pad][0]) | BIT(sockets[pad][1]);
        vibration_start(pad, 3, 20, 0);
        run_queued();
        CHECK_INT(started_port, sockets[pad][0]);
        ready_ports = BIT(sockets[pad][1]);
        vibration_start_fading(pad, 3, 20, 10);
        run_queued();
        CHECK_INT(started_port, sockets[pad][1]);
    }
}

TEST(no_ready_socket_no_task)
{
    map_pads();
    /* another pad's sockets do not count */
    ready_ports = BIT(PDD_PORT_A1) | BIT(PDD_PORT_A2) | BIT(PDD_PORT_C1);
    vibration_start(1, 3, 20, 10);
    vibration_start_fading(1, 3, 20, 10);
    vibration_start(3, 3, 20, 10);
    CHECK_INT(task_count, 0);
    CHECK_INT(stop_time, 0xdead);
}

#ifdef SA_US
TEST(us_pads_go_through_the_map)
{
    us_pad_map_8c754e9c[0] = 2;
    us_pad_map_8c754e9c[1] = -1;
    ready_ports = BIT(PDD_PORT_A1) | BIT(PDD_PORT_B1) | BIT(PDD_PORT_C2);
    vibration_start(0, 3, 20, 0);
    run_queued();
    CHECK_INT(started_port, PDD_PORT_C2);
    vibration_start(1, 3, 20, 0);
    vibration_start_fading(1, 3, 20, 10);
    CHECK_INT(task_count, 1);
    vibration_start_fading(0, 3, 20, 10);
    run_queued();
    CHECK_INT(started_port, PDD_PORT_C2);
}
#endif

TEST(a_demo_stops_both)
{
    map_pads();
    ready_ports = 0xffffffffU;
    demo_playing = TRUE;
    vibration_start(0, 3, 20, 10);
    vibration_start_fading(0, 3, 20, 10);
    vibration_start(0, 0, 20, 10);
    CHECK_INT(task_count, 0);
}

TEST(a_skip_stops_all_but_power_0)
{
    map_pads();
    ready_ports = 0xffffffffU;
    event_skipping = TRUE;
    vibration_start(0, 3, 20, 10);
    vibration_start(0, -1, 20, 10);
    CHECK_INT(task_count, 0);
    vibration_start(0, 0, 20, 0);
    CHECK_INT(task_count, 1);
    /* a fade is not checked */
    vibration_start_fading(0, 3, 20, 10);
    CHECK_INT(task_count, 2);
}

/* ---- the parameters ------------------------------------------------------- */

TEST(power_clamps_and_skips_1)
{
    static const struct {
        int in, out;
    } powers[] = {{0, 0},  {1, 2},   {-1, -2}, {2, 2},  {-2, -2}, {3, 3},
                  {4, 4},  {5, 4},   {100, 4}, {-4, -4}, {-5, -4}, {-100, -4}};
    int i;

    map_pads();
    ready_ports = BIT(PDD_PORT_A1);
    for (i = 0; i < 12; i++) {
        vibration_start(0, powers[i].in, 20, 0);
        CHECK_INT(run_queued()->power, powers[i].out);
        if (powers[i].in != 0) {
            vibration_start_fading(0, powers[i].in, 20, 10);
            CHECK_INT(run_queued()->power, powers[i].out);
        }
    }
}

TEST(freq_clamps_to_7_through_59)
{
    static const struct {
        int in, out;
    } freqs[] = {{-5, 7}, {0, 7}, {6, 7}, {7, 7},   {8, 8},
                 {58, 58}, {59, 59}, {60, 59}, {1000, 59}};
    int i;

    map_pads();
    ready_ports = BIT(PDD_PORT_A1);
    for (i = 0; i < 9; i++) {
        vibration_start(0, 2, freqs[i].in, 0);
        CHECK_INT(run_queued()->freq, freqs[i].out);
        vibration_start_fading(0, 2, freqs[i].in, 1);
        CHECK_INT(run_queued()->freq, freqs[i].out);
    }
}

TEST(time_sets_the_stop_and_keeps_shaking)
{
    static const struct {
        int in, out;
    } times[] = {{1, 1}, {100, 100}, {255, 255}, {256, 255}, {9999, 255}};
    int i;

    map_pads();
    ready_ports = BIT(PDD_PORT_B2);
    for (i = 0; i < 5; i++) {
        PDS_VIBPARAM *param;

        vibration_start(1, 2, 20, times[i].in);
        CHECK_INT(stop_port, PDD_PORT_B2);
        CHECK_INT(stop_time, times[i].out);
        param = run_queued();
        CHECK_INT(param->flag, PDD_VIB_FLAG_CONTINUOUS);
        CHECK_INT(param->inc, 0);
        CHECK_INT(param->unit, 1);
    }
}

TEST(no_time_shakes_once)
{
    static const int times[] = {0, -1, -1000};
    int i;

    map_pads();
    ready_ports = BIT(PDD_PORT_A1);
    for (i = 0; i < 3; i++) {
        vibration_start(0, 2, 20, times[i]);
        CHECK_INT(run_queued()->flag, 0);
    }
    CHECK_INT(stop_time, 0xdead);
}

TEST(the_fades_span_and_inc)
{
    static const struct {
        int power, freq, length;
        int inc;
    } fades[] = {
        /* span 20 * 10 / 12 = 16 */
        {3, 20, 10, 255 / 16},
        /* span 59 * 255 / 16 = 940: an inc of 0 */
        {4, 100, 255, 0},
        /* span 7 * 1 / 8 = 0, so 1 */
        {2, 7, 1, 255},
        /* 1 counts as 2: span 30 * 4 / 8 = 15 */
        {1, 30, 4, 17},
        /* negative power gives a negative span, so 1 */
        {-3, 20, 10, 255},
        {-1, 20, 10, 255},
        /* a negative length too */
        {3, 20, -10, 255},
        /* both negative: span 20 * -10 / -12 = 16 */
        {-3, 20, -10, 15},
        /* span exactly 1 and exactly 255 */
        {4, 16, 1, 255},
        {4, 16, 255, 1},
    };
    int i;

    map_pads();
    ready_ports = BIT(PDD_PORT_D1);
    for (i = 0; i < 10; i++) {
        PDS_VIBPARAM *param;

        vibration_start_fading(3, fades[i].power, fades[i].freq,
                               fades[i].length);
        param = run_queued();
        CHECK_INT(param->inc, fades[i].inc);
        CHECK_INT(param->flag, PDD_VIB_FLAG_CONVERGENCE);
        CHECK_INT(param->unit, 1);
        CHECK_INT(started_port, PDD_PORT_D1);
    }
    CHECK_INT(stop_time, 0xdead);
}

/* ---- the task --------------------------------------------------------------- */

TEST(the_shake_starts_on_the_second_step)
{
    struct task *task;

    map_pads();
    ready_ports = BIT(PDD_PORT_A2);
    vibration_start(0, 3, 30, 0);
    task = &tasks[0];
    CHECK_PTR(task->force, &params[0]);
    CHECK_INT(extras[0].port, PDD_PORT_A2);
    CHECK_INT(extras[0].steps, 0);
    task->step(task);
    CHECK_INT(starts, 0);
    CHECK_INT(destroys, 0);
    CHECK_INT(extras[0].steps, 1);
    task->step(task);
    CHECK_INT(starts, 1);
    CHECK_INT(started_port, PDD_PORT_A2);
    CHECK_INT(started.power, 3);
    CHECK_INT(started.freq, 30);
    CHECK_PTR(destroyed, task);
    /* a step past it does no more */
    task->step(task);
    CHECK_INT(starts, 1);
    CHECK_INT(destroys, 1);
}

TEST(a_failed_task_starts_nothing)
{
    map_pads();
    ready_ports = BIT(PDD_PORT_A1);
    task_fails = TRUE;
    vibration_start(0, 3, 20, 10);
    vibration_start_fading(0, 3, 20, 10);
    CHECK_INT(param_count, 0);
    CHECK_INT(destroys, 0);
    /* the stop time was set before the queue failed */
    CHECK_INT(stop_time, 10);
}

TEST(failed_parameters_destroy_the_task)
{
    map_pads();
    ready_ports = BIT(PDD_PORT_A1);
    heap_fails = TRUE;
    vibration_start(0, 3, 20, 0);
    CHECK_INT(destroys, 1);
    CHECK_PTR(destroyed, &tasks[0]);
    CHECK_PTR(tasks[0].force, NULL);
    vibration_start_fading(0, 3, 20, 10);
    CHECK_INT(destroys, 2);
    CHECK_PTR(destroyed, &tasks[1]);
}

TEST(the_ports_table)
{
    CHECK_INT(sizeof vibration_ports / sizeof vibration_ports[0], 8);
    CHECK_INT(vibration_ports[0], PDD_PORT_A1);
    CHECK_INT(vibration_ports[7], PDD_PORT_D2);
}
