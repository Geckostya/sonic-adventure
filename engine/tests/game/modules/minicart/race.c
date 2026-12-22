/* modules/minicart/race.c: the lights, the laps and the clock */
#include "check.h"

#include "minicart/cart_time.c"
#include "minicart/race.c"

#include "src/object/objects.h"

static struct unit race_unit;
static union {
    struct cart_race race;
    char room[256];
} record;
static Bool no_race;
static int best[CART_LAPS] = {4000, 8000, 12000};
static int kept_splits[CART_LAPS], kept_laps[CART_LAPS];
static int ends;
static struct task *child_of;

#define RACE (&record.race)

struct task *task_create_desc(int level, const struct task_desc *desc,
                              void *arg)
{
    CHECK_INT(level, 2);
    if (no_race) {
        return NULL;
    }
    CHECK(desc->size <= sizeof record);
    unit_init(&race_unit);
    race_unit.task.motion = (struct task_motion *)&record;
    race_unit.task.step = desc->step;
    desc->init(&race_unit.task, arg);
    return &race_unit.task;
}

struct task *task_create_desc_child(struct task *parent,
                                    const struct task_desc *desc, void *arg)
{
    child_of = parent;
    return &units[5].task;
}

void sound_play_near(int se, NJS_POINT3 *pos,
                     const struct sound_falloff *falloff)
{
    CHECK_PTR(pos, NULL);
    say("sound %d;", se);
}

void pad_enable_player(Uint8 player)
{
    say("drive %d;", player);
}

int cart_best_split(Sint8 lap)
{
    return best[lap];
}

int cart_best_time(void)
{
    return best[CART_LAPS - 1];
}

void cart_set_split(Sint8 lap, int time)
{
    kept_splits[lap] = time;
}

void cart_set_lap(Sint8 lap, int time)
{
    kept_laps[lap] = time;
}

void cart_score_start(void)
{
    ends++;
}

void lap_draw(Sint8 lap)
{
    say("lap %d;", lap);
}

void cart_time_draw(int hundredths)
{
    say("time %d;", hundredths);
}

void cart_time_draw_gap(int hundredths, int against)
{
    say("gap %d %d;", hundredths, against);
}

void cart_time_draw_final(int hundredths, int against)
{
    say("final %d %d;", hundredths, against);
}

void njColorBlendingMode(Int target, Int mode)
{
}

static void begin(void)
{
    world_begin();
    cart_race_create();
    frame_step = 1; /* draw nothing */
}

static void step(int steps)
{
    while (steps--) {
        cart_race_step(&race_unit.task);
    }
    world_log[0] = 0;
}

/* the race under way */
static void go(void)
{
    begin();
    cart_race_start_lights();
    step(4 * LIGHT_STEPS);
    CHECK_INT(cart_race_mode(), RACE_GO);
}

/* once round, from the goal's zone to the next */
static void round_track(void)
{
    race_enter_zone(ZONE_PREVIOUS);
    race_enter_zone(ZONE_NEXT);
    race_enter_zone(ZONE_GOAL);
}

TEST(without_a_race_nothing_answers)
{
    world_begin();
    cart_race_kill();
    cart_race_destroy();
    CHECK_INT(cart_race_mode(), RACE_NONE);
    CHECK_INT(cart_race_dial(), 0);
    CHECK_INT(cart_race_reset(), FALSE);
    CHECK_INT(cart_race_start_lights(), FALSE);
    CHECK_PTR(cart_race_create_child(&cart_race_desc, NULL), NULL);
    race_enter_zone(ZONE_GOAL);
    CHECK_LOG("%s", "");
    no_race = TRUE;
    CHECK_PTR(cart_race_create(), NULL);
    CHECK_INT(cart_race_mode(), RACE_NONE);
}

TEST(a_race_waits_for_its_lights)
{
    begin();
    CHECK_INT(cart_race_mode(), RACE_READY);
    step(500);
    CHECK_INT(cart_race_mode(), RACE_READY);
    CHECK_INT(RACE->steps, 0);
    CHECK_INT(RACE->best_time, 12000);
    CHECK_INT(RACE->best_splits[1], 8000);
    CHECK_INT(cart_race_start_lights(), TRUE);
    CHECK_INT(cart_race_start_lights(), FALSE); /* they have started */
    CHECK_INT(cart_race_mode(), RACE_COUNTDOWN);
}

TEST(three_beeps_then_green)
{
    int light;

    begin();
    cart_race_start_lights();
    for (light = 1; light < DIAL_GO; light++) {
        step(LIGHT_STEPS - 1);
        CHECK_INT(cart_race_dial(), light - 1);
        cart_race_step(&race_unit.task);
        CHECK_LOG("sound %d;step children;", SE_LIGHT);
        CHECK_INT(cart_race_dial(), light);
    }
    step(LIGHT_STEPS - 1);
    CHECK_INT(cart_race_mode(), RACE_COUNTDOWN);
    cart_race_step(&race_unit.task);
    CHECK_LOG("sound %d;drive 0;step children;", SE_GO);
    CHECK_INT(cart_race_mode(), RACE_GO);
    CHECK_INT(RACE->steps, 0);
    step(1);
    CHECK_INT(RACE->steps, 1);
}

TEST(three_laps_end_the_race)
{
    int lap;

    go();
    race_enter_zone(ZONE_GOAL); /* the start line, onto lap 0 */
    CHECK_INT(RACE->lap, 0);
    CHECK_INT(cart_race_mode(), RACE_GO);
    for (lap = 0; lap < 2; lap++) {
        step(600 * (lap + 1));
        round_track();
        CHECK_INT(RACE->lap, lap + 1);
        CHECK_INT(cart_race_mode(), RACE_LAP);
    }
    step(1800);
    CHECK_INT(ends, 0);
    round_track();
    CHECK_INT(cart_race_mode(), RACE_FINISH);
    CHECK_INT(ends, 1);
    CHECK_LOG("sound %d;", SE_GOAL);
    CHECK_INT(kept_splits[0], 1000);
    CHECK_INT(kept_splits[1], 3000);
    CHECK_INT(kept_splits[2], 6000);
    CHECK_INT(kept_laps[0], 1000);
    CHECK_INT(kept_laps[1], 2000);
    CHECK_INT(kept_laps[2], 3000);
    /* the clock has stopped */
    step(SPLIT_STEPS - 1);
    CHECK_INT(cart_race_mode(), RACE_FINISH);
    step(1);
    CHECK_INT(cart_race_mode(), RACE_OVER);
    CHECK_INT(RACE->steps, 3600);
    /* and more laps count for nothing */
    round_track();
    CHECK_INT(ends, 1);
}

TEST(the_clock_runs_on_while_a_split_blinks)
{
    go();
    race_enter_zone(ZONE_GOAL);
    step(60);
    round_track();
    step(SPLIT_STEPS - 1);
    CHECK_INT(cart_race_mode(), RACE_LAP);
    step(1);
    CHECK_INT(cart_race_mode(), RACE_GO);
    CHECK_INT(RACE->steps, 60 + SPLIT_STEPS);
    CHECK_INT(RACE->lap_steps[0], 60);
    CHECK_INT(RACE->lap_steps[1], SPLIT_STEPS);
}

/* driving back over the line and on again gains no lap */
TEST(going_back_over_the_goal_takes_the_lap_back)
{
    int i;

    go();
    race_enter_zone(ZONE_GOAL);
    round_track();
    CHECK_INT(RACE->lap, 1);
    for (i = 0; i < 5; i++) {
        race_enter_zone(ZONE_NEXT);
        CHECK_INT(RACE->lap, 0);
        race_enter_zone(ZONE_GOAL);
        CHECK_INT(RACE->lap, 1);
    }
    CHECK_INT(RACE->timed_lap, 1);
    /* the split it blinks is the first crossing's */
    CHECK_INT(RACE->splits[1], 0);
}

TEST(laps_driven_backward_count_down_to_before_the_start)
{
    int i;

    go();
    race_enter_zone(ZONE_GOAL);
    for (i = 0; i < 4; i++) {
        race_enter_zone(ZONE_NEXT);
        race_enter_zone(ZONE_PREVIOUS);
        race_enter_zone(ZONE_GOAL);
    }
    CHECK_INT(RACE->lap, -1);
    /* a lap forward only makes that up */
    round_track();
    CHECK_INT(RACE->lap, 0);
    CHECK_INT(cart_race_mode(), RACE_GO);
}

/* a crossing from the wrong side is no lap */
TEST(the_goal_from_the_zone_after_it_counts_nothing)
{
    go();
    race_enter_zone(ZONE_GOAL);
    race_enter_zone(ZONE_PREVIOUS);
    race_enter_zone(ZONE_GOAL);
    race_enter_zone(ZONE_GOAL);
    CHECK_INT(RACE->lap, 0);
    CHECK_INT(RACE->timed_lap, 0);
}

TEST(the_dial_counts_each_home_stretch)
{
    go();
    CHECK_INT(cart_race_dial(), DIAL_GO);
    race_enter_zone(ZONE_GOAL);
    race_enter_zone(ZONE_PREVIOUS);
    race_enter_zone(ZONE_NEXT);
    CHECK_INT(cart_race_dial(), DIAL_GO + 1);
    race_enter_zone(ZONE_PREVIOUS); /* back, and on again */
    CHECK_INT(cart_race_dial(), DIAL_GO);
    race_enter_zone(ZONE_NEXT);
    race_enter_zone(ZONE_GOAL);
    race_enter_zone(ZONE_PREVIOUS);
    race_enter_zone(ZONE_NEXT);
    CHECK_INT(cart_race_dial(), DIAL_GO + 2);
    race_enter_zone(ZONE_GOAL);
    race_enter_zone(ZONE_PREVIOUS);
    race_enter_zone(ZONE_NEXT);
    CHECK_INT(cart_race_dial(), DIAL_HOME_STRETCH);
}

TEST(the_dial_holds_to_its_ends)
{
    go();
    race_enter_zone(ZONE_GOAL);
    RACE->zone = ZONE_NEXT;
    race_enter_zone(ZONE_PREVIOUS);
    CHECK_INT(cart_race_dial(), DIAL_GO);
    RACE->dial = DIAL_HOME_STRETCH;
    race_enter_zone(ZONE_NEXT);
    CHECK_INT(cart_race_dial(), DIAL_HOME_STRETCH);
    /* a lap not the furthest leaves it alone */
    RACE->timed_lap = 1;
    race_enter_zone(ZONE_PREVIOUS);
    CHECK_INT(cart_race_dial(), DIAL_HOME_STRETCH);
}

TEST(the_clocks_stop_at_a_hundred_minutes)
{
    go();
    race_enter_zone(ZONE_GOAL);
    RACE->steps = RACE->lap_steps[0] = CLOCK_STEPS - 1;
    step(3);
    CHECK_INT(RACE->steps, CLOCK_STEPS);
    CHECK_INT(RACE->lap_steps[0], CLOCK_STEPS);
}

/* a reset clears the first split alone (a known @bug), though a race writes
 * each before it reads it */
TEST(a_reset_leaves_the_later_splits)
{
    int lap;

    go();
    for (lap = 0; lap < CART_LAPS; lap++) {
        RACE->splits[lap] = RACE->lap_steps[lap] = 77;
    }
    RACE->lap = 2;
    CHECK_INT(cart_race_reset(), TRUE);
    CHECK_INT(RACE->splits[0], 0);
    CHECK_INT(RACE->splits[1], 77);
    CHECK_INT(RACE->splits[2], 77);
    CHECK_INT(RACE->lap_steps[2], 0);
    CHECK_INT(RACE->lap, -1);
    CHECK_INT(cart_race_mode(), RACE_READY);
    CHECK_INT(cart_race_dial(), 0);
}

static void draw(void)
{
    world_log[0] = 0;
    cart_race_draw(&race_unit.task);
}

TEST(it_draws_the_clock_a_split_or_the_finish)
{
    go();
    frame_step = 0;
    RACE->steps = 600;
    draw();
    CHECK_LOG("lap 0;time 1000;");
    /* a lap's split blinks with its gap to the best */
    RACE->mode = RACE_LAP;
    RACE->timed_lap = 2;
    RACE->splits[1] = 7000;
    RACE->timer = 3;
    draw();
    CHECK_LOG("lap 2;");
    RACE->timer = 4;
    draw();
    CHECK_LOG("lap 2;time 7000;gap 7000 8000;");
    RACE->timer = 8;
    draw();
    CHECK_LOG("lap 2;");
    RACE->mode = RACE_FINISH;
    draw();
    CHECK_LOG("lap 2;final 1000 12000;");
    RACE->timer = 7;
    draw();
    CHECK_LOG("lap 2;gap 1000 12000;final 1000 12000;");
    RACE->mode = RACE_OVER;
    draw();
    CHECK_LOG("lap 2;final 1000 12000;");
}

TEST(a_hidden_hud_or_a_later_step_draws_nothing)
{
    go();
    draw();
    CHECK_LOG("%s", "");
    frame_step = 0;
    hud_hidden = -1;
    draw();
    CHECK_LOG("%s", "");
    hud_hidden = 1;
    draw();
    CHECK_LOG("lap 0;time 0;");
}

TEST(its_end_leaves_no_race)
{
    begin();
    CHECK_PTR(cart_race_create_child(&cart_race_desc, NULL), &units[5].task);
    CHECK_PTR(child_of, &race_unit.task);
    cart_race_kill();
    CHECK_LOG("kill;");
    CHECK_INT(cart_race_mode(), RACE_NONE);
    cart_race_create();
    cart_race_destroy();
    CHECK_LOG("destroy;");
    CHECK_INT(cart_race_mode(), RACE_NONE);
}
