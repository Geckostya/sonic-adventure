/* modules/b_chaos7/fight.c: the fight with Perfect Chaos: his choice of
 * attack, the rings, the places, the run up him, and both parts' ends */
#include "check.h"

#include "b_chaos7/fight.c"

#define OWN_TASK_KILL
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

/* the tasks of the tests: Chaos and the fight */
#define CHAOS (&children[0].task)
#define MATCH (&children[1].task)
#define CHAOS_BODY CHILD(0)
#define MATCH_BODY CHILD(1)

NJS_MATRIX chaos7_node_matrices[64];

static struct task_motion hero_motion;
static struct player hero_record;
static int fades_drawn, lights;
static Uint8 alpha_drawn, gray_drawn;

void chaos7_set_mode(int mode)
{
    say("mode %d;", mode);
}

void chaos7_shot_start(struct chaos7_shot *shot)
{
    if (shot == &opening_shot) {
        say("opening;");
    } else if (shot >= place_shots && shot < place_shots + 3) {
        say("place %d;", (int)(shot - place_shots));
    } else {
        CHECK(shot >= hit_shots && shot < hit_shots + 6);
        say("hit %d;", (int)(shot - hit_shots));
    }
    chaos7_shot_done = 0;
}

void chaos7_part_2_start(void)
{
    say("part 2;");
}

void chaos7_part_2_end(void)
{
    say("end;");
}

int ring_count(void)
{
    return rings;
}

void ring_add(int count)
{
    rings += count;
}

void ring_reset(void)
{
    rings = 0;
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    CHECK_INT(player, 0);
    say("%s;", mode == PLAYER_MODE_RESET       ? "reset"
               : mode == PLAYER_MODE_BALL      ? "ball"
               : mode == PLAYER_MODE_SUPER_END ? "super end"
                                               : "?");
}

void life_gauge_create_child(int x, int y, int units, struct task *parent)
{
    CHECK_INT(x, 0);
    CHECK_INT(y, 0);
    CHECK_PTR(parent, MATCH);
    say("gauge %d;", units);
}

void time_start(void)
{
    say("time;");
}

void time_stop(void)
{
    say("no time;");
}

void pad_enable_player(Uint8 player)
{
    CHECK_INT(player, 0);
    say("pad;");
}

void pad_disable_player(Uint8 player)
{
    CHECK_INT(player, 0);
    say("no pad;");
}

int sound_play_held(int se, int id, int priority, int volume)
{
    (void)id;
    CHECK_INT(priority, 1);
    CHECK_INT(volume, chaos7_volume);
    say("held %x;", se);
    return 0;
}

void sound_stop(int se)
{
    say("stop %x;", se);
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    CHECK_PTR(parent, MATCH);
    return task_create(flags, 1, step);
}

Float chaos_distance_across(NJS_POINT3 *from, NJS_POINT3 *to)
{
    Float dx = from->x - to->x;
    Float dz = from->z - to->z;

    return njSqrt((dx * dx) + (dz * dz));
}

void njDrawPolygon2D(NJS_POINT2COL *p, Int n, Float pri, Uint32 attr)
{
    (void)pri;
    (void)attr;
    CHECK_INT(n, 4);
    CHECK_FLOAT(p->p[2].x, 640.0F);
    CHECK_FLOAT(p->p[2].y, 480.0F);
    alpha_drawn = p->col[3].argb.a;
    gray_drawn = p->col[3].argb.g;
    fades_drawn++;
}

Bool light_read_disc_sources(Uint16 stage, int act)
{
    CHECK_INT(stage, STAGE_CHAOS7);
    lights = act;
    return TRUE;
}

static NJS_MATRIX stack[16];

static void begin(int mode)
{
    fight_begin();
    njInitMatrix(stack, 16, 0);
    children_begin();
    made = 2;
    CHAOS->work = CHAOS_BODY;
    CHAOS->extra = &chaos;
    MATCH->work = MATCH_BODY;
    CHAOS_BODY->mode = BOSS_READY;
    MATCH_BODY->mode = mode;
    chaos7_boss = CHAOS;
    boss_work = CHAOS_BODY;
    fight_task = MATCH;
    chaos.health = 6.0F;
    chaos.attack_timer = 1000;
    chaos7_boss_heading = 0;
    chaos7_place = chaos7_part_2 = chaos7_won = 0;
    chaos7_shot_done = chaos7_shot_held = 0;
    fight_inside = 0;
    fade_delay = fade_steps_left = 0;
    fade_alpha = fade_rate = 0.0F;
    boss_attacks = 1;
    debug_unlocked = 0;
    memset(pad_records, 0, 2 * sizeof pad_records[0]);
    death_effects[0] = death_effects[1] = death_effects[2] = NULL;
    memset(&hero_record, 0, sizeof hero_record);
    hero_motion.record = &hero_record;
    player_motion[0] = &hero_motion;
    fight_run_speed = 0.0F;
    rings = 50;
    fades_drawn = 0;
    lights = -1;
    frame_step = 0;
    roll_all(0.0F);
}

static int run_until(int mode)
{
    int steps = 0;

    do {
        chaos7_fight_step(MATCH);
        CHECK(++steps < 2000);
    } while (MATCH_BODY->mode != mode);
    return steps;
}

/* ---- his choice ---------------------------------------------------------- */

static Float ahead(Float degrees, Float distance)
{
    hero.pos.x = distance * njCos((Angle)(degrees * 65536.0F / 360.0F));
    hero.pos.z = distance * njSin((Angle)(degrees * 65536.0F / 360.0F));
    return distance_ahead();
}

TEST(he_sees_30_degrees_either_side)
{
    begin(FIGHT_ON);
    hero.pos.y = 9999.0F; /* height doesn't count */
    CHECK_NEAR(ahead(0.0F, 500.0F), 500.0F, 0.1F);
    CHECK_NEAR(ahead(29.0F, 500.0F), 500.0F, 0.1F);
    CHECK_NEAR(ahead(-29.0F, 500.0F), 500.0F, 0.1F);
    CHECK_FLOAT(ahead(31.0F, 500.0F), -1.0F);
    CHECK_FLOAT(ahead(-31.0F, 500.0F), -1.0F);
    CHECK_FLOAT(ahead(180.0F, 500.0F), -1.0F);
    chaos7_boss_heading = 0x8000;
    CHECK_NEAR(ahead(180.0F, 500.0F), 500.0F, 0.1F);
    CHAOS_BODY->mode = BOSS_RAY; /* only while ready */
    CHECK_FLOAT(ahead(180.0F, 500.0F), -1.0F);
}

/* the mode he chose, as the log names it */
static const char *choice(Float distance, Float health, Float share)
{
    static char chosen[sizeof fight_log];

    begin(FIGHT_ON);
    hero.pos.x = distance;
    chaos.health = health;
    chaos.attack_timer = 1;
    roll_all(share);
    choose_attack();
    strcpy(chosen, fight_log);
    return chosen;
}

TEST(his_attack_goes_by_distance_and_health)
{
    CHECK_STR(choice(2999.0F, 4.0F, 0.0F), "mode 3;");
    CHECK_STR(choice(2999.0F, 4.0F, 0.99F), "mode 3;"); /* the ray */
    CHECK_STR(choice(2999.0F, 3.9F, 0.59F), "mode 5;"); /* tornadoes */
    CHECK_STR(choice(2999.0F, 3.9F, 0.61F), "mode 3;");
    CHECK_STR(choice(3000.0F, 6.0F, 0.81F), "mode 3;");
    CHECK_STR(choice(3000.0F, 6.0F, 0.79F), "mode 5;");
    CHECK_STR(choice(3000.0F, 6.0F, 0.41F), "mode 5;");
    CHECK_STR(choice(3999.0F, 6.0F, 0.39F), "mode 4;"); /* breath */
    CHECK_STR(choice(4000.0F, 6.0F, 0.99F), "mode 4;");
}

TEST(he_waits_between_attacks_but_in_part_2)
{
    begin(FIGHT_ON);
    chaos.attack_timer = 3;
    choose_attack();
    choose_attack();
    CHECK_LOG("");
    choose_attack();
    CHECK_LOG("mode 3;");
    CHECK_INT(chaos.attack_timer, 60);
    hero.pos.x = -100.0F; /* behind him the wait stands */
    choose_attack();
    CHECK_INT(chaos.attack_timer, 60);
    hero.pos.x = 100.0F;
    chaos.attack_timer = 1;
    chaos7_part_2 = 1;
    choose_attack();
    CHECK_INT(chaos.attack_timer, 0);
}

/* ---- the rings and the arena --------------------------------------------- */

TEST(a_ring_goes_each_second_and_then_super_sonic)
{
    int i;

    begin(FIGHT_ON);
    rings = 1;
    for (i = 0; i < 59; i++) {
        chaos7_fight_step(MATCH);
    }
    CHECK_INT(rings, 1);
    chaos7_fight_step(MATCH);
    CHECK_INT(rings, 0);
    CHECK_LOG("");
    chaos7_fight_step(MATCH);
    CHECK_LOG("super end;");
    begin(FIGHT_ON);
    chaos.health = 0.0F; /* won, no more go */
    rings = 0;
    chaos7_fight_step(MATCH);
    CHECK_LOG("");
}

TEST(once_near_player_0_stays_within_900)
{
    begin(FIGHT_ON);
    hero.pos.x = 5000.0F;
    keep_inside();
    CHECK_FLOAT(hero.pos.x, 5000.0F);
    hero.pos.x = 900.0F;
    keep_inside();
    CHECK_INT(fight_inside, 0);
    hero.pos.x = 899.0F;
    keep_inside();
    CHECK_INT(fight_inside, 1);
    hero.pos.x = 0.0F;
    hero.pos.y = 44.0F;
    hero.pos.z = -1000.0F;
    keep_inside();
    CHECK_NEAR(hero.pos.x, 0.0F, 0.1F);
    CHECK_FLOAT(hero.pos.y, 44.0F);
    CHECK_NEAR(hero.pos.z, -900.0F, 0.1F);
}

/* ---- the fade ------------------------------------------------------------ */

TEST(a_fade_covers_the_screen_and_a_delay_keeps_others_out)
{
    begin(FIGHT_RUN);
    fight_fade_draw();
    CHECK_INT(fades_drawn, 0);
    chaos7_fade_start(200, 0, 255, 4, 2);
    chaos7_fade_start(0, 100, 0, 10, 0); /* kept out */
    chaos7_fight_step(MATCH);
    CHECK_INT(alpha_drawn, 150);
    CHECK_INT(gray_drawn, 255);
    chaos7_fight_step(MATCH);
    CHECK_INT(alpha_drawn, 100);
    chaos7_fade_start(0, 100, 0, 10, 0);
    chaos7_fight_step(MATCH);
    CHECK_INT(alpha_drawn, 10);
    CHECK_INT(gray_drawn, 0);
    frame_step = 1;
    fight_fade_draw();
    CHECK_INT(fades_drawn, 3);
}

/* ---- the start ----------------------------------------------------------- */

TEST(the_fight_opens_on_him_and_hands_over)
{
    int i;

    begin(FIGHT_START);
    fight_task = NULL;
    chaos7_boss = NULL;
    rings = 3;
    chaos7_fight_step(MATCH);
    CHECK_PTR(fight_task, MATCH);
    CHECK_PTR(chaos7_boss, &children[2].task);
    CHECK_PTR(chaos7_boss->step, chaos7_boss_step);
    CHECK_FLOAT(CHILD(2)->pos.z, -9194.29F);
    CHECK_INT(CHILD(2)->ang.y, 0x4000);
    CHECK_INT(chaos7_boss_heading, 0x4000);
    CHECK_INT(rings, 50);
    CHECK_INT(MATCH_BODY->mode, FIGHT_OPENING);
    chaos7_boss->extra = &chaos;
    chaos7_fight_step(MATCH);
    CHECK_LOG("no time;no pad;opening;");
    CHECK_PTR(children[3].task.step, chaos7_hint_step);
    for (i = 0; i < 120; i++) {
        chaos7_fight_step(MATCH);
    }
    CHECK_LOG("");
    chaos7_fight_step(MATCH);
    CHECK_LOG("mode 13;");
    chaos7_shot_done = 1;
    chaos7_fight_step(MATCH);
    CHECK_LOG("time;gauge 6;");
    CHECK_FLOAT(hero.pos.x, -16.0F);
    CHECK_FLOAT(hero.pos.y, 444.0F);
    CHECK_INT(run_until(FIGHT_ON), 11);
    CHECK_LOG("pad;");
}

TEST(at_the_next_place_he_forms_and_a_shot_ends_by_itself)
{
    begin(FIGHT_PLACE);
    chaos7_place = 2;
    fight_inside = 1;
    chaos7_fight_step(MATCH);
    CHECK_LOG("no time;no pad;place 2;");
    CHECK_INT(fight_inside, 0);
    CHECK_FLOAT(CHAOS_BODY->pos.x, 49.12F);
    CHECK_INT(CHAOS_BODY->ang.y, 0);
    chaos7_fight_step(MATCH);
    CHECK_LOG("mode 10;");
    CHECK_INT(run_until(FIGHT_PAD_WAIT), 901);
    CHECK_LOG("time;"); /* the gauge is there */
    CHECK_FLOAT(hero.pos.x, 4786.0F);
}

TEST(pad_1_turns_his_attacks_off_with_debug_unlocked)
{
    begin(FIGHT_ON);
    chaos.attack_timer = 0;
    pad_records[1].on = PDD_DGT_TX;
    pad_records[1].press = PDD_DGT_TY;
    chaos7_fight_step(MATCH);
    CHECK_INT(boss_attacks, 1);
    CHECK_LOG("mode 3;");
    debug_unlocked = 1;
    chaos.attack_timer = 0;
    chaos7_fight_step(MATCH);
    CHECK_INT(boss_attacks, 0);
    CHECK_LOG("");
    pad_records[1].press = PDD_DGT_TB;
    chaos7_fight_step(MATCH);
    CHECK_INT(chaos7_part_2, 1);
    CHECK_INT(lights, 1);
    chaos7_fight_step(MATCH);
    CHECK_INT(chaos7_part_2, 0);
    CHECK_INT(lights, 0);
}

/* ---- the run up him ------------------------------------------------------ */

TEST(a_fast_run_launches_player_0_into_his_head)
{
    begin(FIGHT_ON);
    hero_record.speed.x = 15.0F;
    chaos7_run_start();
    CHECK_LOG("no pad;mode 7;held 1c1;sound 1c0;");
    CHECK_FLOAT(camera_override_view.pos.x, 405.0F);
    CHECK_INT(MATCH_BODY->mode, FIGHT_RUN);
    chaos7_run_end();
    CHECK_LOG("stop 1c1;ball;");
    CHECK_INT(MATCH_BODY->mode, FIGHT_PULL);
    njUnitMatrix(&chaos7_node_matrices[RUN_NODE]);
    njTranslate(&chaos7_node_matrices[RUN_NODE], 0.0F, 30.0F, 0.0F);
    hero.pos.y = 30.0F;
    chaos7_fight_step(MATCH);
    CHECK_FLOAT(hero.pos.x, 85.0F); /* 15 a step */
    CHECK_FLOAT(hero.pos.y, 30.0F);
    CHECK_INT(run_until(FIGHT_HIT), 4);
    CHECK_LOG("reset;");
}

TEST(a_slow_run_falls_to_the_sea)
{
    begin(FIGHT_ON);
    chaos7_place = 1;
    hero_record.speed.x = 14.9F;
    CHAOS_BODY->ang.y = 0x1234;
    chaos7_run_start();
    fight_log[0] = 0;
    chaos7_run_end();
    CHECK_LOG("stop 1c1;sound 1c3;");
    CHECK_INT(MATCH_BODY->mode, FIGHT_FALL);
    CHECK_INT(hero.ang.y, 0x1234);
    CHECK_FLOAT(thrown.z, -7.0F);
    CHECK_PTR(children[2].task.step, chaos7_damage_ripple_start);
    CHECK_FLOAT(CHILD(2)->pos.x, 100.0F);
    hero.pos.y = 20.0F;
    chaos7_fight_step(MATCH);
    CHECK_LOG("");
    hero.pos.y = 19.0F;
    chaos7_fight_step(MATCH);
    CHECK_LOG("place 1;mode 11;no time;no pad;");
    chaos7_fight_step(MATCH);
    CHECK_INT(MATCH_BODY->mode, FIGHT_MISSED);
    CHAOS_BODY->mode = BOSS_MELTED;
    chaos7_fight_step(MATCH);
    CHECK_INT(MATCH_BODY->mode, FIGHT_PLACE);
    CHECK_INT(chaos7_place, 2);
    MATCH_BODY->mode = FIGHT_MISSED;
    chaos7_fight_step(MATCH);
    CHECK_INT(chaos7_place, 0); /* round the three */
}

TEST(the_run_ends_only_what_it_began)
{
    begin(FIGHT_ON);
    chaos7_run_end();
    CHECK_LOG("stop 1c1;");
    CHECK_INT(MATCH_BODY->mode, FIGHT_ON);
    fight_task = NULL;
    chaos7_run_start();
    chaos7_run_end();
    CHECK_LOG("");
}

TEST(the_run_opens_at_his_place_while_he_stands)
{
    begin(FIGHT_ON);
    chaos7_place = 1;
    CHECK(chaos7_run_open(1));
    CHECK(!chaos7_run_open(0));
    MATCH_BODY->mode = FIGHT_RUN;
    CHECK(chaos7_run_open(1));
    MATCH_BODY->mode = FIGHT_PULL;
    CHECK(!chaos7_run_open(1));
    MATCH_BODY->mode = FIGHT_ON;
    CHAOS_BODY->mode = BOSS_FORM;
    CHECK(!chaos7_run_open(1));
    CHAOS_BODY->mode = BOSS_MELT;
    CHECK(!chaos7_run_open(1));
    CHAOS_BODY->mode = BOSS_MELTED;
    CHECK(!chaos7_run_open(1));
    fight_task = NULL;
    CHECK(!chaos7_run_open(1));
}

/* ---- the hits ------------------------------------------------------------ */

TEST(a_hit_takes_2_and_moves_the_fight_on)
{
    begin(FIGHT_HIT);
    chaos7_place = 2;
    chaos7_fight_step(MATCH);
    CHECK_FLOAT(chaos.health, 4.0F);
    CHECK_LOG("mode 8;hit 4;no time;no pad;");
    chaos7_fight_step(MATCH);
    CHECK_LOG("");
    chaos7_shot_done = 1;
    chaos7_fight_step(MATCH);
    CHECK_LOG("hit 5;mode 8;");
    CHECK_INT(made, 2);
    chaos7_shot_done = 1;
    chaos7_fight_step(MATCH);
    CHECK_LOG("mode 10;");
    CHECK_INT(chaos7_place, 0);
    CHECK_INT(MATCH_BODY->mode, FIGHT_PLACE);
    CHECK_INT(killed, 0);
}

TEST(the_third_hit_starts_part_2)
{
    begin(FIGHT_HIT_END);
    chaos.health = 0.0F;
    chaos7_shot_done = 1;
    chaos7_fight_step(MATCH);
    CHECK_INT(MATCH_BODY->mode, FIGHT_BLACK);
    CHECK_INT(run_until(FIGHT_BLACK_HOLD), 119);
    CHECK_NEAR(alpha_drawn, 255, 3);
    CHECK_INT(gray_drawn, 0);
    CHECK_LOG("part 2;place 1;");
    CHECK_INT(chaos7_part_2, 1);
    CHECK_INT(chaos7_shot_held, 1);
    CHECK_FLOAT(hero.pos.x, 837.0F);
    CHECK_INT(run_until(FIGHT_PART_2), 119);
    CHECK_INT(run_until(FIGHT_OPENING_SHOT), 181);
    CHECK_LOG("gauge 6;mode 10;no time;no pad;");
    CHECK_FLOAT(chaos.health, 6.0F);
    CHECK_INT(chaos7_shot_held, 0);
    /* the wait goes on from the black's, past his mode 13's */
    CHECK_INT(run_until(FIGHT_PAD_WAIT), 720);
    CHECK_LOG("time;gauge 6;");
}

TEST(the_last_hit_clears_the_stage)
{
    begin(FIGHT_HIT);
    chaos7_part_2 = 1;
    chaos.health = 2.0F;
    CHAOS_BODY->pos.x = 77.0F;
    chaos7_fight_step(MATCH);
    chaos7_shot_done = 1;
    chaos7_fight_step(MATCH);
    CHECK_INT(made, 5);
    CHECK_PTR(children[2].task.step, chaos7_death_1_start);
    CHECK_PTR(children[4].task.step, chaos7_death_3_start);
    CHECK_FLOAT(CHILD(4)->pos.x, 77.0F);
    chaos7_shot_done = 1;
    chaos7_fight_step(MATCH);
    CHECK_INT(killed, 2); /* the third burns on */
    CHECK_INT(MATCH_BODY->mode, FIGHT_WON);
    fight_log[0] = 0;
    CHECK_INT(run_until(FIGHT_CLEAR), 120);
    CHECK_LOG("end;");
    CHECK_INT(gray_drawn, 255);
    CHECK_INT(chaos7_won, 0);
    while (!chaos7_won) {
        chaos7_fight_step(MATCH);
    }
    CHECK_LOG("clear;");
    CHECK_INT(killed, 3);
}

TEST(the_fights_end_takes_him_along)
{
    begin(FIGHT_ON);
    fight_destroy(MATCH);
    CHECK_INT(killed, 1);
    CHECK_PTR(fight_task, NULL);
    chaos7_place_boss(CHAOS, 1);
    CHECK_FLOAT(CHAOS_BODY->pos.x, 4714.13F);
    CHECK_INT(chaos7_boss_heading, CHAOS_BODY->ang.y);
    CHECK_INT(CHAOS_BODY->ang.y & 0xffff, 0xc000);
    CHECK_INT(fun_0c9170ba(), 0);
}
