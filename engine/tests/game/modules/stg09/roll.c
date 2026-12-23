/* modules/stg09/roll.c: Roll's three reels, its lines, and what each line
 * gives */
#include "check.h"

#include "stg09/roll.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define ROLL CHILD(0)
#define REELS VARS(ROLL)

static NJS_MATRIX stack[16];
static PDS_PERIPHERAL pad;
static struct task_work hero;
static int draws, mode_set, given, taken, flights, last_se, cleared;
static NJS_MODEL *drawn[6];
static NJS_POINT3 drawn_at[6], drawn_side[6];
static NJS_VECTOR flight;

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task = task_create(flags, 2, step);

    CHECK(step == ring_step);
    task->parent = parent;
    return task;
}

void casino_set_texture(int acts)
{
    CHECK_INT(acts, CASINO_TEXTURES_ACTS_34);
}

void draw_model(NJS_MODEL *model)
{
    drawn[draws % 6] = model;
    drawn_at[draws % 6] = placed(0.0F, 0.0F, 0.0F);
    drawn_side[draws % 6] = placed(0.0F, 0.0F, 1.0F);
    draws++;
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    CHECK_INT(player, 0);
    mode_set = mode;
}

void player_send_flying(Uint8 player, NJS_VECTOR *speed, const Angle *ang,
                        Sint16 steps)
{
    CHECK_INT(player, 0);
    CHECK_INT(ang[0], 0);
    CHECK_INT(ang[1], 0xf800);
    CHECK_INT(ang[2], 0);
    CHECK_INT(steps, 0);
    flight = *speed;
    flights++;
}

void pinball_give_rings(Uint8 count)
{
    given += count;
}

void pinball_take_rings(Uint8 count)
{
    taken += count;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id + priority + volume, 0);
    last_se = se;
    return 0;
}

void object_clear_touch(struct task_work *work, struct task_motion *motion)
{
    CHECK_PTR(work, ROLL);
    CHECK_PTR(motion, NULL);
    cleared++;
}

/* Roll at 100, 200, 300, after its first step */
static void begin(void)
{
    int i;

    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    memset(&hero, 0, sizeof hero);
    memset(&pad, 0, sizeof pad);
    per_info[0] = &pad;
    player_work[0] = &hero;
    casino_flags = 0;
    pinball_view = 0;
    for (i = 0; i < PINBALL_RING_PLACES; i++) {
        pinball_ring_places[i].x = (Float)i;
        pinball_ring_places[i].y = (Float)(i + 100);
        pinball_ring_places[i].z = (Float)(i + 200);
    }
    draws = given = taken = flights = last_se = cleared = 0;
    mode_set = -1;
    task_create(TASK_WORK, 2, roll_step);
    ROLL->pos.x = 100.0F;
    ROLL->pos.y = 200.0F;
    ROLL->pos.z = 300.0F;
    ROLL->flags = 0x1f00;
    casino_flags = 0xffffffff;
    STEP_CHILD(0);
    CHECK_INT((int)casino_flags, (int)~ACT2_COUNTDOWNS);
    casino_flags = 0;
    CHECK_INT(ROLL->flags, 0);
}

/* a step with player 0 touching, or with A just pressed */
static void touch(void)
{
    children[0].collision.flags = COLLISION_HIT;
    STEP_CHILD(0);
    children[0].collision.flags = 0;
}

static void press(void)
{
    pad.press = PDD_DGT_TA;
    STEP_CHILD(0);
    pad.press = 0;
}

/* the reels at rest at a line of symbol, not yet scored */
static void rest(int symbol)
{
    begin();
    ROLL->flags = ROLL_PLAYING | ROLL_UNSCORED;
    REELS->found.symbol = (Sint8)symbol;
    REELS->found.line = symbol == ROLL_NONE ? ROLL_NONE : ROLL_LINE_UP;
}

/* ---- the game ------------------------------------------------------------ */

TEST(a_touch_holds_player_0_and_spins_the_reels)
{
    begin();
    CHECK_INT(children[0].collision.count, 1);
    STEP_CHILD(0);
    CHECK_INT(registered, 1);
    CHECK_INT(cleared, 1);
    CHECK_INT(given, 0);
    touch();
    CHECK_INT(given, 5);
    CHECK_INT(mode_set, PLAYER_MODE_BALL);
    CHECK_AT(hero.pos, 100.0F, 190.0F, 300.0F);
    CHECK_INT(pinball_view, PINBALL_VIEW_MOVING | PINBALL_VIEW_ROLL);
    CHECK_INT(REELS->left, 100);
    CHECK_INT(REELS->middle, 100);
    CHECK_INT(REELS->right, 100);
    CHECK_INT(REELS->found.line, 100);
    CHECK_INT(REELS->found.symbol, 100);
    CHECK_INT(ROLL->ang.x, 0);
    STEP_CHILD(0);
    CHECK_INT(ROLL->ang.x, 0x400);
    CHECK_INT(ROLL->ang.y, 0x400);
    CHECK_INT(ROLL->ang.z, 0x400);
    CHECK_INT(LEFT_STEPS(ROLL), 1);
    CHECK_INT(MIDDLE_STEPS(ROLL), 1);
    CHECK_INT(RIGHT_STEPS(ROLL), 1);
}

TEST(each_touch_starts_one_game)
{
    begin();
    touch();
    ROLL->flags &= ~ROLL_PLAYING;
    touch();
    CHECK_INT(given, 5);
    STEP_CHILD(0);
    touch();
    CHECK_INT(given, 10);
}

TEST(three_presses_stop_the_reels_at_symbols)
{
    int i;

    begin();
    ROLL->ang.y = 0x3000; /* no line comes up for a while */
    touch();
    for (i = 0; i < 5; i++) {
        STEP_CHILD(0);
    }
    pad.press = (Uint32)~PDD_DGT_TA;
    STEP_CHILD(0);
    CHECK(ROLL->flags & ROLL_LEFT_PRESS); /* only A will do */
    press();
    CHECK(!(ROLL->flags & ROLL_LEFT_PRESS));
    CHECK_INT(ROLL->ang.x, 7 * 0x400);
    STEP_CHILD(0);
    CHECK_INT(ROLL->ang.x, 0x2000);
    STEP_CHILD(0);
    CHECK_INT(ROLL->ang.x, 0x2000);
    CHECK_INT(REELS->left, 0);
    CHECK_INT(REELS->middle, 100);
    press(); /* the middle reel's 10th step */
    CHECK_INT(ROLL->ang.y, 0x3000 + (10 * 0x400));
    CHECK(ROLL->flags & ROLL_RIGHT_PRESS);
    STEP_CHILD(0);
    STEP_CHILD(0);
    CHECK_INT(REELS->middle, 100);
    STEP_CHILD(0);
    CHECK_INT(REELS->middle, 0);
    CHECK_INT(ROLL->ang.y, 0x6000);
    CHECK_INT(REELS->right, 100);
    CHECK_INT(ROLL->ang.z, 13 * 0x400);
    press();
    CHECK_INT(ROLL->flags &
                  (ROLL_LEFT_PRESS | ROLL_MIDDLE_PRESS | ROLL_RIGHT_PRESS),
              0);
    CHECK_INT(flights, 0);
}

TEST(the_right_reel_stops_at_its_third_check)
{
    int i;

    begin();
    ROLL->flags = ROLL_PLAYING | ROLL_UNSCORED;
    REELS->right = 100;
    REELS->found.symbol = REELS->found.line = ROLL_NONE;
    ROLL->ang.x = 0x2000;
    ROLL->ang.y = 0x0000;
    ROLL->ang.z = 0x5400; /* it shows no line from 0x6000 to 0x8000 */
    RIGHT_STEPS(ROLL) = 1;
    for (i = 0; i < 3; i++) {
        STEP_CHILD(0);
    }
    CHECK_INT(REELS->found.checks, 0);
    for (i = 0; i < 8; i++) {
        STEP_CHILD(0);
    }
    CHECK_INT(REELS->found.checks, 2);
    CHECK_INT(REELS->right, 100);
    STEP_CHILD(0);
    CHECK_INT(REELS->found.checks, 3);
    CHECK_INT(REELS->right, 0);
    CHECK_INT(ROLL->ang.z, 0x8000);
    CHECK_INT(REELS->found.symbol, ROLL_NONE);
}

/* the line each three reels show, by a plain search of the five */
TEST(a_line_is_the_first_of_five_with_three_like_symbols)
{
    static const int rows[5][3] = {
        {1, 1, 1}, {0, 0, 0}, {-1, -1, -1}, {1, 0, -1}, {-1, 0, 1}};
    static int seen[5][6];
    int left, middle, right, line, none = 0;

    begin();
    for (left = 0; left < 16; left++) {
        for (middle = 0; middle < 16; middle++) {
            for (right = 0; right < 16; right++) {
                int found = ROLL_NONE, symbol = ROLL_NONE;

                for (line = 4; line >= 0; line--) {
                    int a = roll_left_symbols[(left + rows[line][0]) & 15];

                    if (a == roll_middle_symbols[(middle + rows[line][1]) &
                                                 15] &&
                        a == roll_right_symbols[(right + rows[line][2]) & 15]) {
                        found = line;
                        symbol = a;
                    }
                }
                ROLL->ang.x = left * 0x1000;
                ROLL->ang.y = (middle * 0x1000) + 0x10000; /* a turn on */
                ROLL->ang.z = (right * 0x1000) + 0xfff;
                REELS->found.line = REELS->found.symbol = ROLL_NONE;
                REELS->right = 100;
                roll_read(ROLL);
                CHECK_INT(REELS->found.line, found);
                CHECK_INT(REELS->found.symbol, symbol);
                CHECK_INT(REELS->right, found == ROLL_NONE ? 100 : 0);
                if (found == ROLL_NONE) {
                    none++;
                } else {
                    seen[found][symbol]++;
                }
            }
        }
    }
    CHECK(none > 0);
    for (line = 0; line < 5; line++) {
        for (left = 0; left < 6; left++) {
            CHECK(seen[line][left] > 0);
        }
    }
}

/* ---- the pay ------------------------------------------------------------- */

TEST(a_line_scores_once_the_reels_rest)
{
    static const struct {
        int symbol;
        Uint32 running;
        int wait, se;
    } cases[] = {{3, 0, 200, 255},
                 {5, 0, 200, 256},
                 {3, CASINO_COUNTDOWN_ACT2_0, 90, 255},
                 {5, CASINO_COUNTDOWN_ACT2_4, 90, 255},
                 {ROLL_NONE, 0, 30, 0}};
    int i;

    for (i = 0; i < 5; i++) {
        rest(cases[i].symbol);
        casino_flags = cases[i].running;
        STEP_CHILD(0);
        CHECK_INT(TASK_TIMER(ROLL), cases[i].wait);
        CHECK_INT(last_se, cases[i].se);
        CHECK_INT(ROLL->flags, ROLL_PLAYING);
        STEP_CHILD(0);
        CHECK_INT(TASK_TIMER(ROLL), cases[i].wait - 1);
    }
}

TEST(a_prize_shows_50_steps_into_a_lines_hold)
{
    static const struct {
        int symbol;
        Uint32 running;
        Bool shows;
    } cases[] = {{4, 0, TRUE},
                 {0, 0, TRUE},
                 {4, CASINO_COUNTDOWN_ACT2_5, FALSE},
                 {ROLL_NONE, 0, FALSE}};
    int i;

    for (i = 0; i < 4; i++) {
        rest(cases[i].symbol);
        ROLL->flags = ROLL_PLAYING;
        casino_flags = cases[i].running;
        TASK_TIMER(ROLL) = 152;
        STEP_CHILD(0);
        CHECK_INT(made, 1);
        STEP_CHILD(0);
        CHECK_INT(made, 1 + cases[i].shows);
        if (cases[i].shows) {
            CHECK(children[1].task.step == roll_prize_step);
            CHECK_INT(CHILD(1)->mode, cases[i].symbol);
        }
        STEP_CHILD(0);
        CHECK_INT(made, 1 + cases[i].shows);
    }
}

TEST(each_symbol_starts_its_countdown)
{
    static const struct {
        void (*step)(struct task *task);
        Uint32 flags;
        int timer, given, taken, made;
    } cases[] = {
        {pinball_act2_countdown0_step, CASINO_COUNTDOWN_ACT2_0, 5940, 50, 0, 2},
        {pinball_act2_countdown1_step, CASINO_COUNTDOWN_ACT2_1, 1800, 15, 0,
         18},
        {pinball_act2_countdown2_step, CASINO_COUNTDOWN_ACT2_2, 4800, 30, 0, 2},
        {pinball_act2_countdown3_step,
         CASINO_COUNTDOWN_ACT2_3 | CASINO_STOPPER_C_UP, 2700, 15, 0, 2},
        {pinball_act2_countdown4_step, CASINO_COUNTDOWN_ACT2_4, 3600, 50, 0, 2},
        {pinball_act2_countdown5_step, CASINO_COUNTDOWN_ACT2_5, 3600, 0, 50,
         2}};
    int i, j;

    for (i = 0; i < 6; i++) {
        rest(i);
        casino_flags = CASINO_COUNTDOWN0_HIDE_A | CASINO_COUNTDOWN0_HIDE_B;
        pinball_countdown2_place = 9;
        pinball_target_bonuses = 9;
        ROLL->flags = ROLL_PLAYING;
        TASK_TIMER(ROLL) = 1;
        STEP_CHILD(0);
        CHECK(!(ROLL->flags & ROLL_PLAYING));
        CHECK_INT((int)casino_flags,
                  (int)(cases[i].flags |
                        (i ? CASINO_COUNTDOWN0_HIDE_A | CASINO_COUNTDOWN0_HIDE_B
                           : 0)));
        CHECK_INT(made, cases[i].made);
        CHECK(children[1].task.step == cases[i].step);
        CHECK_INT(CHILD(1)->timer, cases[i].timer);
        CHECK_INT(given, cases[i].given);
        CHECK_INT(taken, cases[i].taken);
        CHECK_INT(pinball_countdown2_place, i == 2 ? 0 : 9);
        CHECK_INT(pinball_target_bonuses, i == 4 ? 0 : 9);
        for (j = 2; j < made; j++) {
            CHECK_PTR(children[j].task.parent, &children[1].task);
            CHECK_FLOAT(CHILD(j)->pos.x, (Float)(j - 2));
            CHECK_FLOAT(CHILD(j)->pos.y, (Float)(j + 98));
            CHECK_FLOAT(CHILD(j)->pos.z, (Float)(j + 198));
        }
        CHECK_INT(flights, 1);
        CHECK_INT(mode_set, PLAYER_MODE_SLOPE_ROLL);
        CHECK_INT(pinball_view, PINBALL_VIEW_MOVING | PINBALL_VIEW_TABLE);
        CHECK_NEAR(flight.x, 2.25F, 1e-3F);
        CHECK_FLOAT(flight.y, 0.5F);
        CHECK_NEAR(flight.z, 0.7F, 1e-3F);
    }
}

TEST(a_running_countdown_lets_no_other_start)
{
    static const struct {
        int symbol;
        Uint32 running;
        int given;
        Uint32 added;
    } cases[] = {{0, CASINO_COUNTDOWN_ACT2_1, 0, 0},
                 {5, CASINO_COUNTDOWN_ACT2_4, 0, 0},
                 {0, CASINO_COUNTDOWN_ACT2_5, 0, 0},
                 {5, CASINO_COUNTDOWN_ACT2_5, 100,
                  CASINO_HOUDAI_L_FIRES | CASINO_HOUDAI_R_FIRES},
                 {5, CASINO_COUNTDOWN_ACT2_5 | CASINO_COUNTDOWN_ACT2_0, 0, 0},
                 {ROLL_NONE, 0, 0, 0}};
    int i;

    for (i = 0; i < 6; i++) {
        rest(cases[i].symbol);
        casino_flags = cases[i].running;
        ROLL->flags = ROLL_PLAYING;
        TASK_TIMER(ROLL) = 1;
        STEP_CHILD(0);
        CHECK_INT(flights, 1);
        CHECK_INT(made, 1);
        CHECK_INT(given, cases[i].given);
        CHECK_INT(taken, 0);
        CHECK_INT((int)casino_flags, (int)(cases[i].running | cases[i].added));
    }
}

/* ---- its drawing --------------------------------------------------------- */

TEST(its_reels_draw_at_their_places_on_the_table)
{
    begin();
    REELS->found.line = ROLL_LINE_UP;
    ROLL->ang.x = 0x4000;
    ROLL->ang.y = 0x8000;
    children[0].task.draw(&children[0].task);
    CHECK_INT(draws, 3); /* and no lamp */
    CHECK_PTR(drawn[0], &roll_left_reel_model);
    CHECK_PTR(drawn[1], &roll_middle_reel_model);
    CHECK_PTR(drawn[2], &roll_right_reel_model);
    CHECK_AT(drawn_at[0], -21.0F, -55.0F, 79.0F);
    CHECK_AT(drawn_side[0], -21.0F, -56.0F, 79.0F);
    CHECK_AT(drawn_at[1], 9.0F, -55.0F, 79.0F);
    CHECK_AT(drawn_side[1], 9.0F, -55.0F, 78.0F);
    CHECK_AT(drawn_at[2], 39.0F, -55.0F, 79.0F);
    CHECK_AT(drawn_side[2], 39.0F, -55.0F, 80.0F);
}

TEST(a_lines_three_lamps_flash)
{
    NJS_MODEL *lamps[3][3] = {
        {&roll_upper_left_lamp_model, &roll_upper_lamp_model,
         &roll_upper_right_lamp_model},
        {&roll_left_lamp_model, &roll_center_lamp_model,
         &roll_right_lamp_model},
        {&roll_lower_left_lamp_model, &roll_lower_lamp_model,
         &roll_lower_right_lamp_model}};
    /* the row each line's lamps show, by column */
    static const int rows[5][3] = {
        {0, 0, 0}, {1, 1, 1}, {2, 2, 2}, {0, 1, 2}, {2, 1, 0}};
    int line, column, i;

    begin();
    for (line = 0; line < 5; line++) {
        REELS->found.line = (Sint8)line;
        TASK_TIMER(ROLL) = 8;
        draws = 0;
        children[0].task.draw(&children[0].task);
        CHECK_INT(draws, 6);
        for (column = 0; column < 3; column++) {
            int lit = 0;

            for (i = 0; i < 3; i++) {
                lit += drawn[i] == lamps[rows[line][column]][column];
            }
            CHECK_INT(lit, 1);
        }
        TASK_TIMER(ROLL) = 16;
        draws = 0;
        children[0].task.draw(&children[0].task);
        CHECK_INT(draws, 3);
    }
    REELS->found.line = ROLL_NONE;
    TASK_TIMER(ROLL) = 8;
    draws = 0;
    children[0].task.draw(&children[0].task);
    CHECK_INT(draws, 3);
}
