/* src/player/e102_countdown.c: E-102's last seconds */
#include "check.h"
#include "fakes/xmtrx.h"

#include "player/e102_countdown.c"

static struct task task;
static struct task_work work;
static int minutes_left, seconds_left, frames_left;
static int sounds, untimed;
static struct {
    int number;
    Float x, y, sx, sy, pri;
} sprites[8];
static int count;

void time_get(Uint8 *minutes, Uint8 *seconds, Uint8 *frames)
{
    *minutes = minutes_left;
    *seconds = seconds_left;
    *frames = frames_left;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(se, SE_LAST_SECONDS);
    CHECK_INT(id, 0);
    CHECK_INT(priority, 0);
    CHECK_INT(volume, 0);
    sounds++;
    return 0;
}

void njDrawSprite2D(NJS_SPRITE *sp, Int n, Float pri, Uint32 attr)
{
    CHECK_PTR(sp, &e102time_sprite);
    CHECK_INT(attr, NJD_SPRITE_ALPHA);
    CHECK_INT(untimed, 1);
    sprites[count].number = n;
    sprites[count].x = sp->p.x;
    sprites[count].y = sp->p.y;
    sprites[count].sx = sp->sx;
    sprites[count].sy = sp->sy;
    sprites[count++].pri = pri;
}

void present_untimed(int begin)
{
    untimed += begin ? 1 : -1;
}

static void step(void)
{
    count = 0;
    e102_countdown_step(&task);
    CHECK_INT(untimed, 0);
}

static void setup(int minutes, int seconds)
{
    task.work = &work;
    memset(&work, 0, sizeof work);
    frame_step = 0;
    frame_later_draws = FALSE;
    minutes_left = minutes;
    seconds_left = seconds;
    frames_left = 0;
    sounds = 0;
}

TEST(the_countdown_waits_for_the_last_5_seconds)
{
    setup(0, 6);
    COUNTDOWN(&work)->open = 9.0F;
    step();
    CHECK_INT(work.mode, COUNTDOWN_WAIT);
    CHECK_FLOAT(COUNTDOWN(&work)->open, 0.0F);
    step();
    CHECK_INT(sounds, 0);
    minutes_left = 1;
    seconds_left = 0;
    step();
    CHECK_INT(work.mode, COUNTDOWN_WAIT);
    minutes_left = 0;
    seconds_left = 5;
    step();
    CHECK_INT(work.mode, COUNTDOWN_OPEN);
    CHECK_INT(sounds, 1);
    CHECK_INT(count, 0);
}

TEST(a_countdown_that_starts_late_opens_on_its_first_step)
{
    setup(0, 0);
    step();
    CHECK_INT(work.mode, COUNTDOWN_OPEN);
    CHECK_INT(sounds, 1);
}

TEST(the_countdown_opens_over_8_steps_and_sounds_once)
{
    int i;

    setup(0, 4);
    step();
    for (i = 1; i <= 8; i++) {
        CHECK_INT(work.mode, COUNTDOWN_OPEN);
        step();
        CHECK_FLOAT(COUNTDOWN(&work)->open, i * 0.125F);
        CHECK_INT(count, 2);
    }
    CHECK_INT(work.mode, COUNTDOWN_SHOW);
    step();
    CHECK_INT(work.mode, COUNTDOWN_SHOW);
    seconds_left = 5;
    step();
    CHECK_INT(work.mode, COUNTDOWN_SHOW);
    CHECK_INT(sounds, 1);
}

TEST(more_time_closes_the_countdown_and_it_can_open_again)
{
    int i;

    setup(0, 4);
    for (i = 0; i < 9; i++) {
        step();
    }
    seconds_left = 6;
    step();
    CHECK_INT(work.mode, COUNTDOWN_CLOSE);
    CHECK_FLOAT(COUNTDOWN(&work)->open, 1.0F);
    for (i = 1; i < 8; i++) {
        step();
        CHECK_FLOAT(COUNTDOWN(&work)->open, 1.0F - (i * 0.125F));
        CHECK_INT(count, 2);
    }
    step();
    CHECK_INT(work.mode, COUNTDOWN_WAIT);
    CHECK_INT(count, 0);
    seconds_left = 5;
    step();
    CHECK_INT(work.mode, COUNTDOWN_OPEN);
    CHECK_INT(sounds, 2);
}

TEST(the_digit_is_the_time_and_pulses_twice_a_second)
{
    setup(0, 3);
    work.mode = COUNTDOWN_SHOW;
    COUNTDOWN(&work)->open = 0.5F;
    step();
    CHECK_INT(sprites[0].number, 3);
    CHECK_FLOAT(sprites[0].x, SCREEN_MIDDLE_X);
    CHECK_FLOAT(sprites[0].y, 415.2F);
    CHECK_NEAR(sprites[0].sy, 0.9F * 2.2F, 0.001F);
    CHECK_NEAR(sprites[0].sx, 0.9F * 2.2F * 0.5F, 0.001F);
    CHECK_FLOAT(sprites[0].pri, -2.0F);
    CHECK_INT(sprites[1].number, E102TIME_LASTSEC);
    CHECK_FLOAT(sprites[1].x, SCREEN_MIDDLE_X);
    CHECK_FLOAT(sprites[1].y, 380.0F);
    CHECK_NEAR(sprites[1].sx, 1.1F, 0.001F);
    CHECK_FLOAT(sprites[1].sy, 2.2F);
    CHECK_FLOAT(sprites[1].pri, -3.0F);
    frames_left = 15;
    step();
    CHECK_NEAR(sprites[0].sy, 1.3F * 2.2F, 0.001F);
    frames_left = 30;
    step();
    CHECK_NEAR(sprites[0].sy, 0.9F * 2.2F, 0.00003F);
    /* the second half turns the sine over, and the size keeps its sign */
    frames_left = 45;
    step();
    CHECK_NEAR(sprites[0].sy, 1.3F * 2.2F, 0.001F);
}

TEST(a_closing_countdown_asks_for_a_picture_past_the_digits)
{
    setup(1, 12);
    work.mode = COUNTDOWN_CLOSE;
    COUNTDOWN(&work)->open = 1.0F;
    step();
    CHECK_INT(sprites[0].number, 72);
}

TEST(the_countdown_steps_on_but_draws_once_a_frame)
{
    setup(0, 3);
    work.mode = COUNTDOWN_OPEN;
    frame_step = 1;
    step();
    CHECK_FLOAT(COUNTDOWN(&work)->open, 0.125F);
    CHECK_INT(count, 0);
    frame_later_draws = TRUE;
    step();
    CHECK_INT(count, 2);
}
