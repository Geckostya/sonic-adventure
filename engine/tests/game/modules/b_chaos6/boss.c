/* modules/b_chaos6/boss.c: Chaos 6's modes, each run alone, and how he
 * chooses his attacks against each character */
#include "check.h"

#include "b_chaos6/boss.c"

#define OWN_TASK_KILL
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

/* the disc's frozen figure */
static NJS_MATERIAL ice;
static NJS_MODEL ice_model = {.mats = &ice};
NJS_OBJECT chaos6_frozen_object = {.model = &ice_model};

static struct deform deform;
static struct collision_work hero_collision;
static struct collision_shape hero_shape;
static struct task_motion hero_motion;
static struct player hero_record;
static int character, welds, motion_steps, deforms;
static NJS_POINT3 *offsets[2]; /* the camera's, as last given */

int get_character(void)
{
    return character;
}

int sound_play_for(int se, int id, int priority, int volume, int updates)
{
    (void)se;
    (void)id;
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 0);
    CHECK(updates > 0);
    whirls++;
    return 0;
}

void vibration_start(int pad, int power, int freq, int time)
{
    if (power > 1) { /* the inhale's own hum goes each step */
        say("shake %d %d %d %d;", pad, power, freq, time);
    }
}

void vibration_start_fading(int pad, int power, int freq, int length)
{
    say("fade %d %d %d %d;", pad, power, freq, length);
}

void deform_step(struct deform *given)
{
    CHECK_PTR(given, &deform);
    CHECK_INT(given->mode, DEFORM_RESTORE);
    deforms++;
}

void motion_step(struct task_work *work, struct motion *motion)
{
    CHECK_PTR(work, &boss_body);
    CHECK_PTR(motion, &chaos.motion);
    motion_steps++;
}

void motion_weld(struct task_work *work, struct motion *motion)
{
    CHECK_PTR(motion, &chaos.motion);
    CHECK(motion->welds != NULL);
    welds++;
}

struct task *chaos_fade_alpha(struct task *parent, NJS_OBJECT **objects,
                              Float from, Float to, int steps)
{
    CHECK_PTR(parent, &boss);
    CHECK_INT(steps, 30);
    say("%s %g %g;", objects == chaos6_jets_fade_nodes ? "jets" : "body", from,
        to);
    return NULL;
}

void chaos_effect_trail(NJS_POINT3 *from, NJS_POINT3 *to, int count)
{
    CHECK_PTR(from, &boss_points[1].pos);
    CHECK_PTR(to, &boss_points[1].last);
    CHECK_INT(count, 1);
}

Float chaos_distance_across(NJS_POINT3 *from, NJS_POINT3 *to)
{
    Float dx = from->x - to->x;
    Float dz = from->z - to->z;

    return njSqrt((dx * dx) + (dz * dz));
}

void camera_set_boss_offsets(NJS_POINT3 *target, NJS_POINT3 *place)
{
    offsets[0] = target;
    offsets[1] = place;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    CHECK_PTR(parent, &boss);
    return task_create(flags, 1, step);
}

void task_destroy_children(struct task *task)
{
    CHECK_PTR(task, &boss);
    say("destroy children;");
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    CHECK_INT(player, 0);
    say("%s;", mode == PLAYER_MODE_RESET    ? "reset"
               : mode == PLAYER_MODE_STILL  ? "still"
               : mode == PLAYER_MODE_FREEZE ? "freeze"
                                            : "?");
}

void stream_request_voice(int voice)
{
    say("voice %d;", voice);
}

void chaos6_debris_scatter(int big, int count)
{
    say("debris %d %d;", big, count);
}

void chaos6_shockwave_create(struct task_work *work)
{
    CHECK_PTR(work, &boss_body);
    say("shockwave;");
}

void chaos6_eggman_drop_bomb(void)
{
    say("bomb;");
}

void chaos6_tail_glow_end(void)
{
    say("glow out;");
}

#define MOTION (&chaos.motion)
#define MODES(next, last)                                                      \
    do {                                                                       \
        CHECK_INT(boss_next_mode, next);                                       \
        CHECK_INT(boss_last_mode, last);                                       \
    } while (0)

static void begin(int mode)
{
    fight_begin();
    children_begin();
    roll_all(0.0F);
    memset(&deform, 0, sizeof deform);
    memset(boss_points, 0, sizeof boss_points);
    chaos6_deform = &deform;
    boss_work = &boss_body;
    chaos_record = &chaos;
    boss_body.mode = boss_next_mode = mode;
    chaos.health = 5.0F;
    chaos.motion.welds = body_welds;
    form.full_scale = 3.0F;
    hero.collision = &hero_collision;
    hero_collision.shapes = &hero_shape;
    hero_shape.levels = 1;
    hero_motion.record = &hero_record;
    player_motion[0] = &hero_motion;
    memset(&hero_record, 0, sizeof hero_record);
    character = CHARACTER_SONIC;
    welds = motion_steps = deforms = 0;
    chaos6_inhale_due = 0;
    chaos6_frog_caught = 0;
    chaos6_landed = 0;
    chaos6_shape_row = -1;
}

/* the shapes on, a digit each */
static int shapes_on(void)
{
    int i, on = 0;

    for (i = 0; i < SHAPES; i++) {
        on = (on * 10) + !(boss_shapes[i].flags & SHAPE_OFF);
    }
    return on;
}

TEST(each_row_turns_its_shapes_on)
{
    begin(BOSS_CHASE);
    chaos6_set_shapes(&boss_body, SHAPES_CHASE);
    CHECK_INT(shapes_on(), 1100);
    CHECK_INT(chaos6_shape_row, SHAPES_CHASE);
    chaos6_set_shapes(&boss_body, SHAPES_FROZEN);
    CHECK_INT(shapes_on(), 1);
    chaos6_set_shapes(&boss_body, SHAPES_INHALE);
    CHECK_INT(shapes_on(), 0);
    boss_points[0].pos.x = 4.0F;
    boss_points[1].pos.x = 5.0F;
    chaos6_place_tip_shape(&boss_body, &chaos);
    CHECK_FLOAT(boss_shapes[1].center.x, 5.0F);
    chaos.figures = FIGURE_JETS;
    chaos6_place_tip_shape(&boss_body, &chaos);
    CHECK_FLOAT(boss_shapes[1].center.x, 4.0F);
}

/* ---- the chase ----------------------------------------------------------- */

static void chase(void)
{
    chaos6_chase(&boss_body, &boss_motion, MOTION);
}

TEST(he_chases_after_a_second)
{
    int i;

    begin(BOSS_CHASE);
    chaos.steps = 60;
    chase();
    CHECK_INT(chaos6_shape_row, -1);
    CHECK_INT(chaos.figures, FIGURE_BODY);
    CHECK_INT(MOTION->wanted, BODY_WALK);
    CHECK_FLOAT(form.speed, 0.3F);
    chaos.steps = 61;
    chase();
    CHECK_INT(chaos6_shape_row, SHAPES_CHASE);
    MOTION->current = BODY_WALK;
    chase();
    for (i = 0; i < 30; i++) {
        chase();
    }
    CHECK_INT(steered, 30);
    CHECK_FLOAT(chaos.target.x, 100.0F);
    CHECK_LOG("");
    chase();
    CHECK_LOG("sound 156;");
    chaos.steps = 0x200;
    chase();
    CHECK_LOG("splash 8 0.5 1;");
}

/* ---- melt and form ------------------------------------------------------- */

static void melt_until_done(void (*mode)(struct task_work *work,
                                         struct motion *motion))
{
    int steps = 0;

    boss_return_mode = BOSS_LEAP;
    hero.pos.x = 0.0F;
    hero.pos.z = -9.0F;
    MOTION->current = BODY_WALK;
    mode(&boss_body, MOTION);
    CHECK_INT(boss_body.ang.y & 0xffff, 0xc000);
    CHECK_INT(deform.mode, DEFORM_MELT);
    mode(&boss_body, MOTION);
    CHECK_INT(boss_body.submode, 1);
    MOTION->current = BODY_STAND;
    mode(&boss_body, MOTION);
    CHECK_INT(boss_body.submode, 2);
    CHECK_INT(chaos6_shape_row, SHAPES_MELTED);
    do {
        mode(&boss_body, MOTION);
        CHECK(++steps < 100);
        if (steps == 15) {
            CHECK_NEAR(MOTION->pace, 0.5F, 1e-3F);
            CHECK_FLOAT(chaos.scale.x, 3.0F);
            CHECK_NEAR(chaos.scale.y, 1.5F, 1e-2F);
        }
    } while (boss_body.submode != MODE_DONE);
    CHECK_NEAR(steps, 60, 1);
    CHECK_INT(boss_next_mode, BOSS_LEAP);
    CHECK_INT(deforms, 1);
}

TEST(he_melts_and_forms_in_60_steps)
{
    begin(BOSS_MELT);
    melt_until_done(chaos6_melt);
    CHECK_INT(chaos.figures, FIGURE_PUDDLE);
    CHECK(chaos.flags & CHAOS_NO_BEADS);
    begin(BOSS_FORM);
    chaos.flags = CHAOS_NO_BEADS;
    melt_until_done(chaos6_form);
    CHECK_INT(chaos.figures, FIGURE_BODY);
    CHECK(!(chaos.flags & CHAOS_NO_BEADS));
    CHECK_FLOAT(deform.scale, 0.0F);
}

/* ---- his jets ------------------------------------------------------------ */

TEST(he_changes_into_his_jets_and_back)
{
    int i;

    begin(BOSS_TRANSFORM);
    chaos6_transform(&boss, MOTION);
    CHECK_LOG("body 1 0;");
    for (i = 0; boss_body.submode == 1; i++) {
        chaos6_transform(&boss, MOTION);
        CHECK(i < 100);
    }
    CHECK_INT(i, 30);
    CHECK_INT(chaos.figures, FIGURE_CHANGE);
    CHECK_PTR(MOTION->welds, change_welds);
    CHECK_PTR(MOTION->actions, jets_actions);
    CHECK_INT(MOTION->current, CHANGE_ENTRY);
    CHECK_INT(motion_steps, 0);
    for (i = 0; boss_body.submode != MODE_DONE; i++) {
        chaos6_transform(&boss, MOTION);
        CHECK(i < 300);
    }
    CHECK_INT(i, 179);
    CHECK_LOG("jets 0 1;");
    MODES(BOSS_JETS, BOSS_TRANSFORM);
    CHECK_INT(chaos.figures, FIGURE_BODY | FIGURE_JETS);
    CHECK_PTR(MOTION->welds, jets_welds);
    CHECK_FLOAT(form.model_y, 2.0F);
    CHECK_INT(motion_steps, 2); /* the old one ends, the new begins */
    CHECK(!(motion_flags & MOTION_HOLDING));
    begin(BOSS_UNTRANSFORM);
    MOTION->welds = jets_welds;
    chaos6_untransform(&boss, MOTION);
    CHECK_LOG("jets 1 0;");
    for (i = 0; boss_body.submode == 1; i++) {
        chaos6_untransform(&boss, MOTION);
        CHECK(i < 100);
    }
    CHECK_INT(i, 60);
    CHECK_FLOAT(MOTION->frame, 179.0F);
    for (i = 0; boss_body.submode != MODE_DONE; i++) {
        chaos6_untransform(&boss, MOTION);
        CHECK(i < 300);
    }
    CHECK_INT(i, 179);
    CHECK_LOG("body 0 1;");
    MODES(BOSS_CHASE, BOSS_UNTRANSFORM);
    CHECK_INT(chaos.figures, FIGURE_BODY);
    CHECK_PTR(MOTION->actions, body_actions);
    CHECK_FLOAT(form.model_y, 10.0F);
}

static int jets_until(int submode)
{
    int steps = 0;

    do {
        chaos6_fire_jets(&boss_body, &boss_motion, MOTION);
        CHECK(++steps < 1000);
    } while (boss_body.submode != submode);
    return steps;
}

TEST(he_fires_his_jets_for_4_seconds)
{
    begin(BOSS_JETS);
    chaos6_jets_aim_scale = 0.5F;
    CHECK_INT(jets_until(2), 120);
    CHECK_PTR(offsets[0], &jets_target_offset);
    CHECK_INT(MOTION->wanted, JETS_FORM_FIRE);
    CHECK_INT(made, 2);
    CHECK_PTR(children[0].task.step, chaos6_tail_glow_start);
    CHECK_PTR(children[1].task.step, chaos6_jets_step);
    CHECK_FLOAT(chaos6_jets_aim_object.scl[0], 50.0F);
    CHECK_INT(chaos6_jets_aim_object.ang[1], 0x4000);
    hero.pos.x = 0.0F;
    hero.pos.z = 900.0F; /* the aim reaches 220 */
    chaos6_fire_jets(&boss_body, &boss_motion, MOTION);
    CHECK_FLOAT(chaos6_jets_aim_object.scl[0], 110.0F);
    CHECK_INT(chaos6_jets_aim_object.ang[1], 0);
    CHECK_INT(jets_until(3), 239);
    chaos6_fire_jets(&boss_body, &boss_motion, MOTION);
    CHECK_LOG("sound 188;shake 0 4 45 0;");
    CHECK_INT(MOTION->wanted, JETS_FORM_STOP);
    chaos6_fire_jets(&boss_body, &boss_motion, MOTION);
    CHECK_INT(boss_body.submode, 4);
    motion_flags |= MOTION_HOLDING;
    jets_until(5);
    CHECK(CHILD(1)->flags & JETS_END);
    CHECK_INT(jets_until(MODE_DONE), 241);
    CHECK_LOG("glow out;");
    CHECK_PTR(offsets[0], &camera_target_offset);
    MODES(BOSS_UNTRANSFORM, BOSS_JETS);
}

TEST(his_jets_stop_as_one_hits)
{
    begin(BOSS_JETS);
    jets_until(2);
    CHILD(1)->flags = JETS_HIT;
    CHECK_INT(jets_until(3), 1);
}

/* ---- frozen -------------------------------------------------------------- */

static int frozen_until(int submode)
{
    int steps = 0;

    do {
        chaos6_frozen(&boss, MOTION);
        CHECK(++steps < 1000);
    } while (boss_body.submode != submode);
    return steps;
}

static void freeze(Float health)
{
    begin(BOSS_FROZEN);
    chaos6_hint_waiting = 0;
    chaos.health = health;
    chaos.figures = FIGURE_BODY;
    chaos6_frozen(&boss, MOTION);
    CHECK_INT(shapes_on(), 1);
    CHECK_INT(MOTION->wanted, BODY_FREEZE);
    CHECK_LOG("reset;");
    chaos6_frozen(&boss, MOTION);
    CHECK_INT(boss_body.submode, 1);
    motion_flags |= MOTION_HOLDING;
    chaos6_frozen(&boss, MOTION);
    CHECK_INT(chaos.figures, FIGURE_BODY | FIGURE_FROZEN);
    CHECK_LOG("voice 179;");
    CHECK_NEAR(frozen_until(3), 30, 1);
    CHECK_INT(ice.diffuse.argb.a, 255);
}

TEST(frozen_he_thaws_after_5_seconds)
{
    freeze(5.0F);
    CHECK_INT(frozen_until(4), 300);
    CHECK_LOG("sound 191;");
    CHECK(!(motion_flags & MOTION_HOLDING));
    CHECK_NEAR(frozen_until(MODE_DONE), 30, 1);
    MODES(BOSS_CHASE, BOSS_FROZEN);
    CHECK_INT(chaos.figures, FIGURE_BODY);
    CHECK_FLOAT(chaos.health, 5.0F);
    CHECK_INT(ice.diffuse.argb.a, 0);
}

TEST(a_hit_breaks_the_ice_off_him)
{
    freeze(5.0F);
    boss_body.flags = COLLISION_DAMAGED;
    chaos6_frozen(&boss, MOTION);
    CHECK_FLOAT(chaos.health, 4.0F);
    CHECK_FLOAT(thrown.x, -2.0F);
    CHECK_FLOAT(thrown.y, 2.0F);
    CHECK_INT(chaos.figures, FIGURE_BODY);
    chaos6_frozen(&boss, MOTION);
    CHECK_LOG("fade 0 7 59 6;sound 182;debris 0 40;");
    CHECK_INT(MOTION->wanted, BODY_FROZEN_HIT);
    CHECK_INT(boss_next_mode, BOSS_CHASE); /* he already stands */
    freeze(5.0F);
    boss_body.flags = COLLISION_DAMAGED;
    hero_shape.levels = 2; /* a stronger attack */
    chaos6_frozen(&boss, MOTION);
    CHECK_FLOAT(chaos.health, 3.0F);
    MOTION->current = BODY_FROZEN_HIT;
    chaos6_frozen(&boss, MOTION);
    CHECK_INT(boss_next_mode, BOSS_FROZEN); /* until he does */
}

TEST(the_last_hit_breaks_him)
{
    freeze(1.0F);
    boss_body.flags = COLLISION_DAMAGED;
    hero_shape.levels = 3;
    chaos6_frozen(&boss, MOTION);
    CHECK_FLOAT(chaos.health, -1.0F);
    fight_log[0] = 0;
    CHECK_INT(frozen_until(MODE_DONE), 181);
    CHECK_LOG("sound 182;debris 1 50;clear;destroy children;");
    CHECK_INT(chaos.figures, 0);
    MODES(BOSS_DEFEATED, BOSS_FROZEN);
    /* Knuckles is put on the ship's floor, 744 at least */
    character = CHARACTER_KNUCKLES;
    floor_near = floor_far = 700.0F;
    boss_body.submode = 6;
    VARS(&boss_body)->mode.steps = 0;
    hero.pos.y = 0.0F;
    chaos6_frozen(&boss, MOTION);
    CHECK_FLOAT(hero.pos.y, 744.0F);
    boss_body.submode = 6;
    VARS(&boss_body)->mode.steps = 0;
    hero.pos.y = 900.0F; /* never down */
    chaos6_frozen(&boss, MOTION);
    CHECK_FLOAT(hero.pos.y, 900.0F);
}

TEST(only_sonic_hears_the_voice_and_not_over_the_hint)
{
    begin(BOSS_FROZEN);
    motion_flags = MOTION_HOLDING;
    boss_body.submode = 1;
    chaos6_hint_waiting = 1;
    chaos6_frozen(&boss, MOTION);
    CHECK_LOG("");
    boss_body.submode = 1;
    chaos6_hint_waiting = 0;
    character = CHARACTER_KNUCKLES;
    chaos6_frozen(&boss, MOTION);
    CHECK_LOG("");
}

/* ---- the inhale ---------------------------------------------------------- */

static void inhale_begin(void)
{
    begin(BOSS_INHALE);
    chaos6_inhale_speed = 2.0F;
    chaos6_inhale_reach = 20.0F;
    chaos6_inhale(&boss, MOTION);
    CHECK_INT(MOTION->wanted, BODY_INHALE_START);
    CHECK_INT(shapes_on(), 0);
    chaos6_inhale(&boss, MOTION);
    CHECK_INT(made, 0);
    MOTION->current = BODY_INHALING;
    chaos6_inhale(&boss, MOTION);
    CHECK_PTR(children[0].task.step, chaos6_inhale_step);
    CHECK_INT(boss_body.submode, 2);
}

TEST(his_inhale_pulls_2_a_step_and_ends)
{
    int i;

    inhale_begin();
    hero.pos.x = 249.0F;
    chaos6_inhale(&boss, MOTION);
    CHECK_FLOAT(hero.pos.x, 247.0F);
    hero.pos.x = 250.0F; /* out of its range */
    for (i = 1; i < 240; i++) {
        chaos6_inhale(&boss, MOTION);
    }
    CHECK_FLOAT(hero.pos.x, 250.0F);
    CHECK_INT(boss_body.submode, 4);
    chaos6_inhale(&boss, MOTION);
    CHECK_INT(MOTION->wanted, BODY_INHALE_END);
    chaos6_inhale(&boss, MOTION);
    CHECK_INT(boss_next_mode, BOSS_INHALE);
    MOTION->current = BODY_STAND;
    chaos6_inhale(&boss, MOTION);
    MODES(BOSS_CHASE, BOSS_INHALE);
}

static Float pull(Float x, Float y, Float z)
{
    hero.pos.x = x;
    hero.pos.y = y;
    hero.pos.z = z;
    CHECK(!chaos6_inhale_pull(&hero));
    return njSqrt(((hero.pos.x - x) * (hero.pos.x - x)) +
                  ((hero.pos.z - z) * (hero.pos.z - z)));
}

TEST(it_pulls_only_in_front_and_near_its_height)
{
    inhale_begin();
    CHECK_NEAR(pull(100.0F, 44.9F, 0.0F), 2.0F, 1e-3F);
    CHECK_FLOAT(pull(100.0F, 45.0F, 0.0F), 0.0F);
    CHECK_FLOAT(pull(100.0F, -45.0F, 0.0F), 0.0F);
    CHECK_NEAR(pull(60.0F, 0.0F, 99.0F), 2.0F, 1e-3F); /* 60 degrees */
    CHECK_FLOAT(pull(50.0F, 0.0F, 90.0F), 0.0F);
    CHECK_FLOAT(pull(50.0F, 0.0F, -90.0F), 0.0F);
    MOTION->current = BODY_CATCH;
    CHECK_FLOAT(pull(100.0F, 0.0F, 0.0F), 0.0F);
    MOTION->current = BODY_INHALING;
    boss_body.mode = BOSS_CHASE;
    CHECK_FLOAT(pull(1.0F, 0.0F, 0.0F), 0.0F);
}

TEST(caught_player_0_spins_and_is_thrown)
{
    inhale_begin();
    hero.pos.x = 20.0F;
    chaos6_inhale(&boss, MOTION);
    CHECK_INT(boss_body.submode, 3);
    CHECK_INT(MOTION->wanted, BODY_CATCH);
    CHECK_LOG("still;shake 0 4 30 0;");
    boss_points[0].pos.y = 33.0F;
    chaos6_inhale(&boss, MOTION);
    CHECK_FLOAT(hero.pos.x, 0.0F);
    CHECK_FLOAT(hero.pos.y, 33.0F); /* in his mouth */
    CHECK_INT(hero.ang.x, 0x800);
    CHECK_INT(hero.ang.y, 0x1000);
    CHECK_INT(hero.ang.z, 0x1800);
    MOTION->current = BODY_THROW;
    MOTION->frame = 19.9F;
    chaos6_inhale(&boss, MOTION);
    CHECK(!threw);
    MOTION->frame = 20.0F;
    boss_body.ang.y = 0x1000;
    chaos6_inhale(&boss, MOTION);
    CHECK(threw);
    CHECK_FLOAT(thrown.x, -2.0F);
    CHECK_FLOAT(thrown.y, 2.0F);
    CHECK_INT(hero.ang.x, 0);
    CHECK_INT(hero.ang.y, 0x3000);
    CHECK(hero.flags & PLAYER_HURT);
    CHECK_LOG("reset;");
    CHECK_INT(boss_body.submode, 5);
}

TEST(who_holds_something_is_frozen_unhurt)
{
    inhale_begin();
    hero.pos.x = 20.0F;
    hero.flags = PLAYER_HOLDING; /* a freezer */
    chaos6_inhale(&boss, MOTION);
    fight_log[0] = 0;
    MOTION->current = BODY_THROW;
    MOTION->frame = 20.0F;
    chaos6_inhale(&boss, MOTION);
    CHECK_LOG("reset;freeze;");
    CHECK(!(hero.flags & PLAYER_HURT));
}

/* ---- the strike and the leaps -------------------------------------------- */

TEST(his_strike_drops_a_bomb_after)
{
    begin(BOSS_STRIKE);
    chaos6_strike(&boss, MOTION);
    CHECK_LOG("sound 18a;");
    CHECK_INT(MOTION->wanted, BODY_STRIKE);
    CHECK_PTR(offsets[1], &strike_place_offset);
    MOTION->current = BODY_STRIKE;
    chaos6_strike(&boss, MOTION);
    CHECK_LOG("");
    MOTION->current = BODY_STAND;
    chaos6_strike(&boss, MOTION);
    CHECK_LOG("bomb;");
    CHECK_PTR(offsets[1], &camera_place_offset);
    MODES(BOSS_CHASE, BOSS_STRIKE);
}

static int leap_until(int submode)
{
    int steps = 0;

    do {
        chaos6_leap(&boss, &boss_motion, MOTION);
        CHECK(++steps < 500);
    } while (boss_body.submode != submode);
    return steps;
}

TEST(he_leaps_three_quarters_of_the_way)
{
    begin(BOSS_LEAP);
    rolls[0] = 0.51F; /* once */
    chaos.ground = 744.0F;
    boss_body.pos.y = 744.0F;
    hero.pos.z = -40.0F;
    chaos6_leap(&boss, &boss_motion, MOTION);
    CHECK_INT(MOTION->wanted, BODY_LEAP_START);
    CHECK_INT(boss_body.submode, 2);
    MOTION->current = BODY_LEAP;
    chaos6_leap(&boss, &boss_motion, MOTION);
    CHECK_LOG("sound 180;");
    CHECK_NEAR(leap_until(4), 74, 1); /* 2 up, less gravity a step */
    CHECK_NEAR(boss_body.pos.y, 744.0F + 72.5F, 1.0F);
    CHECK_NEAR(leap_until(5), 73, 2);
    CHECK_FLOAT(boss_body.pos.y, 744.0F);
    CHECK_NEAR(boss_body.pos.x, 75.0F, 1.0F);
    CHECK_NEAR(boss_body.pos.z, -30.0F, 1.0F);
    CHECK_LOG("shockwave;sound 185;shake 0 5 15 0;");
    CHECK_INT(chaos6_landed, 1);
    MOTION->current = BODY_LAND;
    chaos6_leap(&boss, &boss_motion, MOTION);
    CHECK_LOG("");
    MOTION->current = BODY_STAND;
    chaos6_leap(&boss, &boss_motion, MOTION);
    CHECK_LOG("bomb;");
    MODES(BOSS_CHASE, BOSS_LEAP);
}

TEST(half_the_time_he_leaps_twice)
{
    begin(BOSS_LEAP);
    rolls[0] = 0.5F;
    chaos6_leap(&boss, &boss_motion, MOTION);
    MOTION->current = BODY_LEAP;
    leap_until(5);
    fight_log[0] = 0;
    MOTION->current = BODY_STAND;
    chaos6_leap(&boss, &boss_motion, MOTION);
    CHECK_INT(boss_body.submode, 1);
    CHECK_LOG("");
    MOTION->current = BODY_LEAP;
    leap_until(5);
    MOTION->current = BODY_STAND;
    chaos6_leap(&boss, &boss_motion, MOTION);
    CHECK_INT(boss_next_mode, BOSS_CHASE);
}

TEST(he_leaps_home_and_goes_on)
{
    int steps = 0;

    begin(BOSS_LEAP_HOME);
    boss_return_mode = BOSS_TRANSFORM;
    form.center.x = 80.0F;
    form.center.z = 20.0F;
    chaos6_leap_home(&boss, &boss_motion, MOTION);
    CHECK_LOG("");
    MOTION->current = BODY_LEAP;
    while (boss_body.submode != 4) {
        chaos6_leap_home(&boss, &boss_motion, MOTION);
        CHECK(++steps < 500);
    }
    CHECK_NEAR(boss_body.pos.x, 80.0F, 1.0F);
    CHECK_NEAR(boss_body.pos.z, 20.0F, 1.0F);
    CHECK_LOG("sound 180;sound 185;shake 0 5 15 0;");
    CHECK_INT(chaos6_landed, 0);
    MOTION->current = BODY_STAND;
    chaos6_leap_home(&boss, &boss_motion, MOTION);
    MODES(BOSS_TRANSFORM, BOSS_LEAP_HOME);
}

/* ---- the weave and the retreat ------------------------------------------- */

TEST(he_weaves_four_legs_45_degrees_off)
{
    int i, legs = 0;

    begin(BOSS_WEAVE);
    hero.pos.x = 100000.0F;
    chaos6_weave(&boss, &boss_motion, &chaos);
    CHECK_INT(MOTION->wanted, BODY_FAST_WALK);
    CHECK_NEAR(chaos.target.x, 106.066F, 0.05F);
    CHECK_NEAR(chaos.target.z, -106.066F, 0.05F); /* one way */
    CHECK_NEAR(boss_motion.speed.x, 0.56568F, 1e-3F);
    form.center.x = 100.0F; /* keep the arena's middle by him */
    for (i = 0; boss_body.submode != MODE_DONE; i++) {
        CHECK(i < 1000);
        form.center = boss_body.pos;
        chaos6_weave(&boss, &boss_motion, &chaos);
        if (boss_body.submode == 1) {
            legs++;
            if (legs == 1) {
                CHECK_NEAR(boss_body.pos.x, 99.0F, 1.0F); /* within 10 */
            }
        }
    }
    CHECK_INT(legs, 3);
    CHECK_NEAR(i, 4 * 175, 5);
    CHECK_NEAR(boss_body.pos.z, 0.0F, 1.0F); /* and the other */
    MODES(BOSS_CHASE, BOSS_WEAVE);
}

TEST(a_leg_out_of_the_arena_ends_his_weave)
{
    begin(BOSS_WEAVE);
    form.center.x = -100.0F; /* the first ends 232 from it */
    chaos6_weave(&boss, &boss_motion, &chaos);
    MODES(BOSS_CHASE, BOSS_WEAVE);
}

TEST(he_retreats_to_150_from_the_middle)
{
    int i;

    begin(BOSS_RETREAT);
    for (i = 0; boss_next_mode == BOSS_RETREAT; i++) {
        chaos6_retreat(&boss, &boss_motion, MOTION);
        CHECK(i < 300);
    }
    CHECK_NEAR(i, 188, 1);
    CHECK_NEAR(boss_body.pos.x, -150.4F, 0.5F); /* backward */
    CHECK_INT(faced, i);
    MODES(BOSS_CHASE, BOSS_RETREAT);
}

TEST(hooked_he_stands_until_it_ends)
{
    begin(BOSS_FROG_HOOKED);
    chaos6_idle(&boss_body, MOTION);
    chaos6_idle(&boss_body, MOTION);
    CHECK_INT(MOTION->wanted, BODY_STAND);
    CHECK_INT(boss_next_mode, BOSS_FROG_HOOKED);
    boss_body.submode = MODE_DONE;
    chaos6_idle(&boss_body, MOTION);
    CHECK_INT(boss_next_mode, BOSS_CHASE);
}

/* ---- his choice ---------------------------------------------------------- */

TEST(he_attacks_every_8_to_16_seconds)
{
    begin(BOSS_CHASE);
    chaos.attack_timer = 2;
    rolls[0] = 0.5F;
    CHECK(!chaos6_step_attack_timer(&boss_body, &chaos));
    CHECK(chaos6_step_attack_timer(&boss_body, &chaos));
    CHECK_INT(chaos.attack_timer, 720);
    chaos.attack_timer = 1;
    boss_next_mode = BOSS_FROZEN; /* only while he chases on */
    CHECK(!chaos6_step_attack_timer(&boss_body, &chaos));
    boss_next_mode = BOSS_CHASE;
    boss_body.mode = BOSS_LEAP;
    CHECK(!chaos6_step_attack_timer(&boss_body, &chaos));
    CHECK_INT(chaos.attack_timer, 1);
}

/* his next mode, and the one after it if he goes home first */
static int attack(Float health, int due, Float distance, Float share)
{
    begin(BOSS_CHASE);
    chaos.health = health;
    chaos.attack_timer = 1;
    chaos6_inhale_due = due;
    hero.pos.x = distance;
    roll_all(share);
    chaos6_choose_attack(&boss_body, &chaos);
    CHECK_INT(chaos6_inhale_due, !due);
    if (boss_next_mode == BOSS_LEAP_HOME) {
        CHECK_INT(boss_return_mode, BOSS_TRANSFORM);
    } else {
        CHECK_INT(boss_return_mode, BOSS_CHASE);
    }
    return boss_next_mode;
}

TEST(his_attack_goes_by_distance_and_every_second_inhales)
{
    Float health;

    for (health = 1.0F; health <= 5.0F; health += 1.0F) {
        CHECK_INT(attack(health, 0, 99.0F, 0.69F), BOSS_STRIKE);
        CHECK_INT(attack(health, 0, 99.0F, 0.75F), BOSS_LEAP_HOME);
        CHECK_INT(attack(health, 0, 99.0F, 0.81F), BOSS_LEAP);
        CHECK_INT(attack(health, 0, 100.0F, 0.69F), BOSS_LEAP_HOME);
        CHECK_INT(attack(health, 0, 149.0F, 0.71F), BOSS_LEAP);
        CHECK_INT(attack(health, 0, 150.0F, 0.29F), BOSS_LEAP_HOME);
        CHECK_INT(attack(health, 0, 150.0F, 0.31F), BOSS_LEAP);
        CHECK_INT(attack(health, 1, 99.0F, 0.64F), BOSS_INHALE);
        /* weak, a third of the time he doesn't */
        CHECK_INT(attack(health, 1, 99.0F, 0.66F),
                  health < 3.0F ? BOSS_CHASE : BOSS_INHALE);
    }
}

static int big_attack(Float distance, Float share)
{
    begin(BOSS_CHASE);
    chaos.attack_timer = 1;
    hero.pos.x = distance;
    hero.pos.y = 5000.0F; /* his height doesn't count */
    roll_all(share);
    chaos6_choose_big_attack(&boss_body, &chaos);
    return boss_next_mode;
}

TEST(against_big_he_keeps_off_and_weaves)
{
    CHECK_INT(big_attack(99.0F, 0.81F), BOSS_STRIKE);
    CHECK_INT(big_attack(99.0F, 0.79F), BOSS_RETREAT);
    CHECK_INT(big_attack(99.0F, 0.31F), BOSS_RETREAT);
    CHECK_INT(big_attack(99.0F, 0.29F), BOSS_WEAVE);
    CHECK_INT(big_attack(100.0F, 0.81F), BOSS_LEAP);
    CHECK_INT(big_attack(100.0F, 0.79F), BOSS_WEAVE);
}

TEST(with_froggy_hooked_he_stands)
{
    begin(BOSS_WEAVE);
    chaos6_frog_caught = 1;
    chaos6_choose_big_attack(&boss_body, &chaos);
    MODES(BOSS_FROG_HOOKED, BOSS_WEAVE);
    begin(BOSS_LEAP);
    chaos6_frog_caught = 1;
    chaos6_choose_big_attack(&boss_body, &chaos);
    CHECK_INT(boss_next_mode, BOSS_LEAP); /* after his leap */
}

TEST(bombs_fall_only_as_he_walks_or_strikes)
{
    int mode;

    begin(BOSS_CHASE);
    for (mode = 0; mode <= BOSS_RETREAT; mode++) {
        boss_body.mode = mode;
        CHECK_INT(chaos6_bombs_paused(),
                  mode != BOSS_START && mode != BOSS_CHASE &&
                      mode != BOSS_WEAVE && mode != BOSS_STRIKE);
    }
}

TEST(another_can_set_his_mode)
{
    begin(BOSS_CHASE);
    chaos6_set_mode(BOSS_CHASE);
    CHECK_INT(boss_last_mode, 0);
    chaos6_set_mode(BOSS_FROZEN);
    MODES(BOSS_FROZEN, BOSS_CHASE);
}

/* ---- his start ----------------------------------------------------------- */

TEST(he_starts_once_the_camera_is_round)
{
    begin(BOSS_START);
    chaos6_started = 0;
    camera_swing_done = 0;
    chaos6_step_mode(&boss);
    CHECK_INT(boss_next_mode, BOSS_START);
    camera_swing_done = 1;
    chaos.steps = 77;
    chaos6_step_mode(&boss);
    MODES(BOSS_CHASE, BOSS_START);
    CHECK_INT(chaos.steps, 0);
    CHECK_INT(made, 1);
    CHECK_PTR(children[0].task.step, chaos6_hint_step);
    chaos6_step_mode(&boss); /* the hint comes once */
    CHECK_INT(made, 1);
}

TEST(knuckles_is_lifted_off_what_hurts)
{
    begin(BOSS_CHASE);
    chaos6_knuckles_lift(&boss);
    CHECK(!threw);
    hero_record.ground_flags = WORLD_HURTS;
    chaos6_knuckles_lift(&boss);
    CHECK(threw);
    CHECK_FLOAT(thrown.y, 3.0F);
    threw = FALSE;
    hero_record.effects = PLAYER_FALLING;
    chaos6_knuckles_lift(&boss);
    CHECK(!threw);
}
