/* modules/shooting/hud.c: the sky chase's score, combo and bonuses */
#include "check.h"

#include "shooting/hud.c"

#include "src/object/objects.h"

static int gauges;
static int numbers;
static Bool second_act;

int gauge_place[3];

void gauge_create(int x, int y, int lives)
{
    gauges++;
    gauge_place[0] = x;
    gauge_place[1] = y;
    gauge_place[2] = lives;
}

Uint16 stage_get_stage_act(void)
{
    return (second_act ? STAGE_SHOOTING2 : STAGE_SHOOTING1) << 8;
}

void hud_draw_number(struct hud_number *number)
{
    CHECK_PTR(number, &score_digits);
    numbers++;
}

void njDrawSprite2D(NJS_SPRITE *sprite, Int n, Float pri, Uint32 attr)
{
    CHECK_PTR(sprite, &score_label);
}

void njColorBlendingMode(Int target, Int mode)
{
}

static struct collision_work target, bullet;
static struct task_work target_work;

/* the hud past its first step, and a target a shot has hit */
static void begin(void)
{
    world_begin();
    shooting_hud_step(SELF);
    target_work.collision = &target;
    target.hit = &bullet;
    bullet.owner = &players[1].task;
    players[1].task.step = shooting_shot_step;
}

static void step(int steps)
{
    while (steps--) {
        shooting_hud_step(SELF);
    }
}

TEST(it_starts_with_five_lives_and_nothing_hit)
{
    shooting_score = 700;
    score = 700;
    shoot_hit_rate = 40.0F;
    begin();
    CHECK_INT(WORK->mode, HUD_RUN);
    CHECK_INT(shooting_score, 0);
    CHECK_INT(score, 0);
    CHECK_FLOAT(shooting_lives, 5.0F);
    CHECK_FLOAT(shoot_hit_rate, 0.0F);
    CHECK_INT(gauges, 1);
    CHECK_INT(gauge_place[0], 288);
    CHECK_INT(gauge_place[1], 420);
    CHECK_INT(gauge_place[2], 5);
    CHECK_INT(numbers, 0);
}

TEST(each_step_shows_the_score_and_the_lives)
{
    begin();
    shooting_score = 1234;
    shooting_lives = 2.5F;
    rings_shown = 7;
    step(1);
    CHECK_INT(score_digits.value, 1234);
    CHECK_FLOAT(gauge_health, 2.5F);
    CHECK_INT(rings_shown, -1);
    CHECK_INT(numbers, 1);
}

TEST(a_combo_multiplies_up_to_ten)
{
    int hit, sum = 0;

    begin();
    for (hit = 1; hit <= 13; hit++) {
        shooting_score_hit(100, &target_work);
        sum += 100 * (hit < 10 ? hit : 10);
        CHECK_INT(shooting_score, sum);
        CHECK_INT(score, sum);
    }
}

TEST(a_combo_lapses_sixty_steps_after_its_last_hit)
{
    begin();
    shooting_score_hit(10, &target_work); /* 10 */
    step(59);
    shooting_score_hit(10, &target_work); /* 20 more */
    CHECK_INT(shooting_score, 30);
    step(59);
    shooting_score_hit(10, &target_work); /* 30 more */
    CHECK_INT(shooting_score, 60);
    step(60);
    shooting_score_hit(10, &target_work); /* as the first */
    CHECK_INT(shooting_score, 70);
    /* a long wait leaves the count at 0 */
    step(500);
    CHECK_INT(combo_steps, 0);
    CHECK_INT(combo_multiple, 1);
}

TEST(what_isnt_a_shot_scores_nothing)
{
    begin();
    players[1].task.step = shooting_hud_step;
    shooting_score = 40;
    shooting_score_hit(100, &target_work);
    CHECK_INT(shooting_score, 40);
    CHECK_INT(score, 40);
    CHECK_INT(combo_multiple, 1);
}

/* a bullet's lock is below 0, and was to score double: it is read unsigned
 * (a known @bug) */
TEST(a_bullets_hit_scores_no_more_than_a_beams)
{
    begin();
    ((struct shot_vars *)&PLAYER(1)->vars)->lock = -1;
    shooting_score_hit(100, &target_work);
    CHECK_INT(shooting_score, 100);
}

TEST(the_score_stops_at_99999)
{
    begin();
    shooting_score = 99899;
    shooting_score_hit(99, &target_work);
    CHECK_INT(shooting_score, 99998);
    shooting_score_hit(1, &target_work);
    CHECK_INT(shooting_score, 99999);
    shooting_score_hit(500, &target_work);
    CHECK_INT(shooting_score, 99999);
    CHECK_INT(score, 99999);
}

TEST(the_time_bonus_falls_each_half_minute)
{
    static const struct {
        int steps, bonus;
    } bonuses[] = {{0, 2000},   {1799, 2000}, {1800, 1000}, {3599, 1000},
                   {3600, 500}, {5399, 500},  {5400, 0},    {90000, 0}};
    size_t i;

    begin();
    for (i = 0; i < sizeof bonuses / sizeof *bonuses; i++) {
        shooting_score = 100;
        score = 5;
        shooting_time_bonus(bonuses[i].steps);
        CHECK_INT(shooting_score, 100 + bonuses[i].bonus);
        /* no bonus leaves the stage's score as it was */
        CHECK_INT(score, bonuses[i].bonus ? 100 + bonuses[i].bonus : 5);
    }
}

/* only a hit holds the score to its most: the bonus takes it past, though
 * the number drawn is held to it */
TEST(the_time_bonus_goes_past_the_most)
{
    begin();
    shooting_score = SCORE_MAX;
    shooting_time_bonus(0);
    CHECK_INT(shooting_score, SCORE_MAX + 2000);
    CHECK_INT(score, SCORE_MAX + 2000);
    CHECK_INT(score_digits.max, SCORE_MAX);
}

TEST(the_hit_rate_is_a_share_of_the_acts_targets)
{
    int i;

    begin();
    for (i = 0; i < 91; i++) {
        shooting_count_hit();
    }
    CHECK_FLOAT(shoot_hit_rate, 0.0F);
    step(1);
    CHECK_FLOAT(shoot_hit_rate, 100.0F);
    second_act = TRUE;
    WORK->mode = HUD_INIT;
    step(1);
    for (i = 0; i < 44; i++) {
        shooting_count_hit();
    }
    step(1);
    CHECK_FLOAT(shoot_hit_rate, 25.0F);
}

TEST(a_lost_game_says_so_and_counts_no_more)
{
    begin();
    WORK->mode = HUD_GAME_OVER;
    shooting_score = 50;
    shooting_count_hit();
    step(1);
    CHECK_LOG("print %d GAME OVER;", (int)(NJM_LOCATION(16, 15) & 0xffff));
    CHECK_INT(numbers, 1);
    CHECK_INT(score_digits.value, 0);
    CHECK_FLOAT(shoot_hit_rate, 0.0F);
}
