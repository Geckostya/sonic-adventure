/* the frame timer, src/system/timer.c: timer 1 counts down from a second's
 * ticks at 12.5 MHz, and each time comes back in thousandths of a vsync.
 * the test maps the timer unit's registers at their console address and
 * plays the hardware's count by writing TCNT1 */
#include "check.h"

#include "system/timer.c"

#define REGISTERS 0xffd80000UL
#define SECOND 12500000U
/* a tick in thousandths of a vsync, as timer.c computes it in floats */
#define VSYNCS_PER_TICK (0.08F * 0.001F * 60.0F)

int draw_debug_counts[DRAW_DEBUG_COUNTS];

/* Kamui's end-of-render callback as timer_start sets it */
static PKMCALLBACKFUNC end_of_render;
static void *end_of_render_argument = (void *)1;
static int callbacks_set;
KMSTATUS kmSetEORCallback(PKMCALLBACKFUNC callback, void *argument)
{
    end_of_render = callback;
    end_of_render_argument = argument;
    callbacks_set++;
    return KMSTATUS_SUCCESS;
}

/* njPrintD's calls, in order */
static struct {
    Int loc, val, digit;
} prints[TIMER_COUNTS + 1];
static int print_count;
void njPrintD(Int loc, Int val, Int digit)
{
    if (print_count < TIMER_COUNTS + 1) {
        prints[print_count].loc = loc;
        prints[print_count].val = val;
        prints[print_count].digit = digit;
    }
    print_count++;
}

static void map_registers(void)
{
    host_map(REGISTERS, 0x100);
}

static void count(Uint32 ticks_left)
{
    TCNT1 = ticks_left;
}

TEST(globals_start_with_the_debug_page_off_and_drawing_on)
{
    CHECK_INT(debug_page, 0);
    CHECK_INT(draw_off, FALSE);
}

TEST(start_runs_timer_1_from_a_second_with_other_timers_kept)
{
    int i;

    map_registers();
    /* timers 0 and 2 run, and timer 1's registers hold garbage */
    TSTR = 0x05;
    TCR1 = 0xffff;
    TCOR1 = 1;
    TCNT1 = 2;
    for (i = 0; i < DRAW_DEBUG_COUNTS; i++) {
        draw_debug_counts[i] = 100 + i;
    }
    timer_start();
    CHECK_INT(TSTR, 0x05 | STR1);
    CHECK_INT(TCR1, TCR_PCLK_4);
    CHECK_INT(TCOR1, SECOND);
    CHECK_INT(TCNT1, SECOND);
    CHECK_INT(timer_marked, SECOND);
    for (i = 0; i < DRAW_DEBUG_COUNTS; i++) {
        CHECK_INT(draw_debug_counts[i], 0);
    }
    for (i = 0; i < TIMER_COUNTS; i++) {
        CHECK_INT(timer_counts[i], -1);
    }
}

TEST(start_sets_the_end_of_render_callback_once_with_a_null_argument)
{
    map_registers();
    timer_start();
    CHECK_INT(callbacks_set, 1);
    CHECK_PTR(end_of_render, timer_end_of_render);
    CHECK_PTR(end_of_render_argument, NULL);
}

TEST(start_twice_keeps_timer_1_running)
{
    map_registers();
    TSTR = 0;
    timer_start();
    count(1234);
    timer_start();
    CHECK_INT(TSTR, STR1);
    CHECK_INT(TCNT1, SECOND);
}

TEST(elapsed_is_zero_at_the_start_and_a_second_at_the_reload)
{
    map_registers();
    timer_start();
    CHECK_FLOAT(timer_elapsed(), 0.0F);
    /* the last tick before the reload: a second, 60 vsyncs, less a tick */
    count(1);
    CHECK_NEAR(timer_elapsed(), 60000.0 - VSYNCS_PER_TICK, 0.01);
    count(0);
    CHECK_NEAR(timer_elapsed(), 60000.0, 0.01);
}

TEST(elapsed_at_one_vsync)
{
    map_registers();
    timer_start();
    count(SECOND - SECOND / 60);
    CHECK_NEAR(timer_elapsed(), 1000.0, 0.01);
}

TEST(elapsed_leaves_the_mark)
{
    map_registers();
    timer_start();
    count(SECOND / 2);
    (void)timer_elapsed();
    CHECK_INT(timer_marked, SECOND);
}

TEST(elapsed_and_mark_moves_the_mark_to_now)
{
    map_registers();
    timer_start();
    count(SECOND - 2 * (SECOND / 60));
    CHECK_NEAR(timer_elapsed_and_mark(), 2000.0, 0.01);
    CHECK_INT(timer_marked, SECOND - 2 * (SECOND / 60));
    /* a lap from there, with no tick gone, is 0 */
    CHECK_FLOAT(timer_lap(), 0.0F);
}

TEST(lap_counts_from_the_mark_and_moves_it)
{
    map_registers();
    timer_start();
    count(SECOND - 1000);
    timer_mark();
    CHECK_INT(timer_marked, SECOND - 1000);
    count(SECOND - 1000 - SECOND / 60);
    CHECK_NEAR(timer_lap(), 1000.0, 0.01);
    CHECK_INT(timer_marked, SECOND - 1000 - SECOND / 60);
    /* the next lap starts where that one ended */
    count(SECOND - 1000 - SECOND / 30);
    CHECK_NEAR(timer_lap(), 1000.0, 0.01);
}

TEST(lap_of_a_single_tick)
{
    map_registers();
    timer_start();
    count(500);
    timer_mark();
    count(499);
    CHECK_FLOAT(timer_lap(), 1 * VSYNCS_PER_TICK);
}

TEST(lap_across_the_reload_wraps_to_a_huge_time)
{
    /* the count reloads to a second after 0, so a mark near 0 and a count
     * after the reload give the unsigned difference's wrap: the timer
     * keeps no count of reloads */
    map_registers();
    timer_start();
    count(10);
    timer_mark();
    count(SECOND - 10);
    CHECK_NEAR(timer_lap(), (double)(Uint32)(10U - (SECOND - 10)) * VSYNCS_PER_TICK,
               1.0);
    CHECK(timer_lap() == 0.0F);
}

TEST(render_time_is_zero_until_a_render_ends)
{
    map_registers();
    timer_start();
    /* timer_rendered starts at 0, so before any render the time is a
     * whole second */
    CHECK_NEAR(timer_render_time(), 60000.0, 0.01);
}

TEST(end_of_render_records_the_count_and_calls_ninja_and_the_host)
{
    map_registers();
    timer_start();
    count(SECOND - 3 * (SECOND / 60));
    end_of_render(end_of_render_argument);
    CHECK_INT(timer_rendered, SECOND - 3 * (SECOND / 60));
    CHECK_NEAR(timer_render_time(), 3000.0, 0.01);
    CHECK_INT(stub_calls("njSetEORflag"), 1);
    CHECK_INT(stub_calls("host_serve_request"), 1);
    /* a render's end moves no mark */
    CHECK_INT(timer_marked, SECOND);
}

TEST(render_time_keeps_the_last_render_as_the_count_moves_on)
{
    map_registers();
    timer_start();
    count(SECOND - 100);
    end_of_render(NULL);
    count(5);
    CHECK_NEAR(timer_render_time(), 100 * VSYNCS_PER_TICK, 0.0001);
}

TEST(show_counts_prints_nothing_without_the_debug_page)
{
    int i;

    map_registers();
    timer_start();
    for (i = 0; i < TIMER_COUNTS; i++) {
        timer_counts[i] = 9;
    }
    debug_page = 0;
    timer_show_counts();
    CHECK_INT(print_count, 0);
}

TEST(show_counts_prints_nothing_after_a_start)
{
    map_registers();
    timer_start();
    debug_page = 1;
    timer_show_counts();
    CHECK_INT(print_count, 0);
}

TEST(show_counts_prints_each_count_above_zero_plus_one_on_its_row)
{
    map_registers();
    timer_start();
    debug_page = 3;
    /* 0 and -1 print nothing; 1 is the least that prints */
    timer_counts[0] = 0;
    timer_counts[1] = 1;
    timer_counts[4] = 0x7ffffffe;
    timer_counts[7] = 42;
    timer_show_counts();
    CHECK_INT(print_count, 3);
    CHECK_INT(prints[0].loc, NJM_LOCATION(35, 17));
    CHECK_INT(prints[0].val, 2);
    CHECK_INT(prints[0].digit, 4);
    CHECK_INT(prints[1].loc, NJM_LOCATION(35, 20));
    CHECK_INT(prints[1].val, 0x7fffffff);
    CHECK_INT(prints[2].loc, NJM_LOCATION(35, 23));
    CHECK_INT(prints[2].val, 43);
}
