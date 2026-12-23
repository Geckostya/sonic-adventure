/* modules/b_egm2/hints.c: Tikal's two hints, Eggman's lines and the smoke's
 * sound */
#include "check.h"

#include "b_egm2/hints.c"

#include "modules/b_egm2/walker.h"

static int minutes_now, seconds_now, retries;

struct task *tikal_hint_create(struct script_page *pages, Sint32 voice)
{
    CHECK(pages == hint_pages[0] || pages == hint_pages[1]);
    say("hint %d %x;", pages == hint_pages[1], voice);
    return NULL;
}

void tikal_hint_end(void)
{
    say("hint off;");
}

void stream_request_voice(int voice)
{
    say("voice %x;", voice);
}

int stage_get_retries(void)
{
    return retries;
}

void time_get(Uint8 *minutes, Uint8 *seconds, Uint8 *frames)
{
    *minutes = minutes_now;
    *seconds = seconds_now;
    *frames = 0;
}

static void begin(void)
{
    walker_begin(EGG_WALKER_WALK);
    minutes_now = seconds_now = retries = 0;
    falls = 0;
    hint_delay = 0;
    hint_legs_shown = hint_cockpit_shown = FALSE;
    life_gauge_health = 5.0F;
}

static void step(void)
{
    egg_walker_hint_legs();
    egg_walker_hint_cockpit();
}

TEST(the_legs_after_a_minute_and_a_half)
{
    begin();
    minutes_now = 1;
    seconds_now = 30;
    step();
    CHECK_LOG("");
    seconds_now = 31;
    step();
    CHECK_LOG("hint 0 1b3;");
    CHECK_INT(hint_delay, HINT_WAIT);
    step();
    CHECK_LOG("");
}

TEST(the_legs_at_once_on_a_retry)
{
    begin();
    retries = 1;
    step();
    step();
    CHECK_LOG("hint 0 1b3;");
}

/* though on a retry the step that finds he fell shows it all the same */
TEST(no_legs_once_he_fell)
{
    begin();
    egg_walker_count_fall();
    step();
    minutes_now = 5;
    step();
    CHECK_LOG("");
    begin();
    egg_walker_count_fall();
    retries = 1;
    step();
    CHECK_LOG("hint 0 1b3;");
}

TEST(the_cockpit_after_three_falls)
{
    begin();
    egg_walker_count_fall();
    egg_walker_count_fall();
    step();
    CHECK_LOG("");
    egg_walker_count_fall();
    step();
    step();
    CHECK_LOG("hint 1 337;");
}

TEST(the_cockpit_waits_300_steps_on_the_legs)
{
    int steps;

    begin();
    retries = 1;
    falls = 3;
    step();
    CHECK_LOG("hint 0 1b3;");
    for (steps = 0; fight_log[0] == 0; steps++) {
        step();
        CHECK(steps < 1000);
    }
    CHECK_INT(steps, HINT_WAIT);
    CHECK_LOG("hint 1 337;");
}

TEST(no_cockpit_once_hit)
{
    begin();
    life_gauge_health = 4.0F;
    step();
    falls = 3;
    step();
    CHECK_LOG("");
    begin(); /* the hit found with the third fall is too late */
    life_gauge_health = 4.0F;
    falls = 3;
    step();
    CHECK_LOG("hint 1 337;");
}

TEST(his_lines)
{
    int line;

    begin();
    for (line = 0; line < 6; line++) {
        egg_walker_voice(line);
    }
    hint_show(2);
    CHECK_LOG("voice b0;voice b1;voice ae;voice af;voice b2;");
    egg_walker_hint_end();
    CHECK_LOG("hint off;");
}

TEST(the_smoke_sounds_a_second)
{
    int steps;

    begin();
    egg_walker_smoke_reset();
    egg_walker_smoke_step();
    CHECK_INT(whirls, 0);
    egg_walker_smoke_hold();
    egg_walker_smoke_step();
    CHECK_INT(whirls, 1);
    for (steps = 0; fight_log[0] == 0; steps++) {
        egg_walker_smoke_step();
        CHECK(steps < 100);
    }
    CHECK_INT(steps, SMOKE_HOLD);
    CHECK_LOG("stop 1de;");
    egg_walker_smoke_step();
    CHECK_INT(whirls, 1);
    egg_walker_smoke_hold(); /* held on, it goes on */
    egg_walker_smoke_step();
    for (steps = 0; steps < 200; steps++) {
        egg_walker_smoke_hold();
        egg_walker_smoke_step();
    }
    CHECK_LOG("");
    CHECK_INT(whirls, 2);
}
