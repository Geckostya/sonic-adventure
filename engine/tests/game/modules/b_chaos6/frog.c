/* modules/b_chaos6/frog.c: Big's frog inside the boss, from its ride to its
 * landing */
#include "check.h"

#include <ninja.h>

#include "b_chaos6/frog.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

static struct camera_state view;
struct camera_state *const camera_state = &view;
static struct task_work camera_body;
struct task_work *camera_work = &camera_body;

static NJS_MATRIX stack[16];
static struct task_work hero, body, lure_body;
static struct task lure;
static struct fish_motion motion;
static NJS_MOTION swim, kick;
static NJS_POINT3 hook, frog_at, mark_at, mark_x;
static NJS_VECTOR swept;
static Bool editing;
static int hooks, fights, clears, weak, strong, kicks, bites, draws, marks;

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    return editing;
}

Float chaos_distance_across(NJS_POINT3 *from, NJS_POINT3 *to)
{
    Float x = from->x - to->x;
    Float z = from->z - to->z;

    return njSqrt((x * x) + (z * z));
}

void chaos6_set_mode(int mode)
{
    CHECK_INT(mode, BOSS_FROG_HOOKED);
    hooks++;
}

void vibration_start(int pad, int power, int freq, int time)
{
    CHECK_INT(pad, 0);
    if (power == 5) {
        CHECK_INT(freq, 15);
        CHECK_INT(time, 4);
        strong++;
    } else {
        CHECK_INT(power, 1);
        CHECK_INT(freq, 48);
        CHECK_INT(time, 0);
        weak++;
    }
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id + priority + volume, 0);
    if (se == 808) {
        kicks++;
    } else {
        CHECK_INT(se, 1312);
        bites++;
    }
    return 0;
}

void fishing_start_fight(void)
{
    fights++;
}

void fishing_hook_point(NJS_POINT3 *pos)
{
    *pos = hook;
}

Bool world_sweep_all_hit(NJS_POINT3 *pos, NJS_VECTOR *speed, struct angles *ang,
                         Float radius)
{
    CHECK_PTR(pos, &CHILD(0)->pos);
    CHECK_INT(ang->x | ang->y | ang->z, 0);
    CHECK_FLOAT(radius, 1.0F);
    swept = *speed;
    return FALSE;
}

void stage_clear(void)
{
    clears++;
}

void model_weld(NJS_OBJECT *object, NJS_MOTION *weld_motion, Float frame,
                struct model_weld *welds)
{
    CHECK_PTR(object, VARS(CHILD(0))->action->object);
    CHECK_PTR(weld_motion, VARS(CHILD(0))->action->motion);
    CHECK_FLOAT(frame, VARS(CHILD(0))->time.frame);
    CHECK_PTR(welds, chaos6_frog_welds);
}

void draw_action(NJS_ACTION *action, Float frame)
{
    CHECK_PTR(action, VARS(CHILD(0))->action);
    CHECK_FLOAT(frame, VARS(CHILD(0))->time.frame);
    frog_at = placed(0.0F, 0.0F, 0.0F);
    draws++;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object, &frog_mark_object);
    mark_at = placed(0.0F, 0.0F, 0.0F);
    mark_x = placed(1.0F, 0.0F, 0.0F);
    marks++;
}

static void begin(void)
{
    children_begin();
    roll_all(0.9F);
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(&body, 0, sizeof body);
    memset(&lure, 0, sizeof lure);
    memset(&lure_body, 0, sizeof lure_body);
    memset(&motion, 0, sizeof motion);
    memset(&camera_body, 0, sizeof camera_body);
    swim.nbFrame = 60;
    kick.nbFrame = 50;
    frog_swim_action.motion = &swim;
    frog_kick_action.motion = &kick;
    body.pos.x = 100.0F;
    body.pos.y = 700.0F;
    body.pos.z = 300.0F;
    body.ang.y = 0x4000;
    boss_work = &body;
    hero.pos.x = 5000.0F;
    hero.mode = BIG_REEL;
    player_work[0] = &hero;
    lure_body.pos.x = -5000.0F;
    lure.work = &lure_body;
    big_lure = &lure;
    fishing_flags = 0;
    chaos6_frog_caught = FALSE;
    editing = FALSE;
    hooks = fights = clears = weak = strong = kicks = bites = draws = marks = 0;
    task_create(TASK_WORK, 1, chaos6_frog_step);
    children[0].task.motion = (struct task_motion *)&motion;
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* put the lure so far from where the frog is now */
static void cast(Float x, Float y, Float z)
{
    lure_body.pos = CHILD(0)->pos;
    lure_body.pos.x += x;
    lure_body.pos.y += y;
    lure_body.pos.z += z;
}

/* ---- the ride ----------------------------------------------------------- */

TEST(it_waits_for_a_lure)
{
    begin();
    big_lure = NULL;
    step(1);
    CHECK_INT(draws, 0);
    big_lure = &lure;
    lure.work = NULL;
    step(1);
    CHECK_INT(draws, 0);
    lure.work = &lure_body;
    editing = TRUE;
    step(3);
    CHECK_INT(CHILD(0)->mode, FROG_START);
    CHECK_INT(draws, 3);
    editing = FALSE;
    step(1);
    CHECK_INT(CHILD(0)->mode, FROG_RIDE);
    CHECK_FLOAT(motion.weight, 1000.0F);
    CHECK_FLOAT(CHILD(0)->scl.x, 1.0F);
}

TEST(it_rides_its_path_inside_him)
{
    begin();
    step(2);
    CHECK_AT(CHILD(0)->pos, 100.0F + (14.0F * njSin(24)),
             718.0F + (8.0F * njSin(54)), 315.0F);
    step(99);
    CHECK_AT(CHILD(0)->pos, 100.0F + (14.0F * njSin(2400)),
             718.0F + (8.0F * njSin(5400)), 315.0F);
    body.ang.y = 0;
    step(1);
    CHECK_AT(CHILD(0)->pos, 115.0F, 718.0F + (8.0F * njSin(5454)),
             300.0F - (14.0F * njSin(2424)));
}

TEST(it_turns_a_degree_every_third_step)
{
    begin();
    step(2);
    CHECK_INT(CHILD(0)->ang.y, 182);
    step(2);
    CHECK_INT(CHILD(0)->ang.y, 182);
    step(1);
    CHECK_INT(CHILD(0)->ang.y, 364);
    CHECK_FLOAT(VARS(CHILD(0))->time.frame, 4.0F);
    step(55);
    CHECK_FLOAT(VARS(CHILD(0))->time.frame, 59.0F);
    step(1);
    CHECK_FLOAT(VARS(CHILD(0))->time.frame, 0.0F);
}

TEST(its_mark_faces_the_camera)
{
    begin();
    step(2);
    CHILD(0)->pos.x = 1.0F;
    CHILD(0)->pos.y = 2.0F;
    CHILD(0)->pos.z = 3.0F;
    CHILD(0)->ang.y = 0x4000;
    children[0].task.draw(&children[0].task);
    CHECK_AT(frog_at, 1.0F, 2.0F, 1.0F);
    CHECK_AT(mark_at, 1.0F, 2.0F, 33.0F);
    CHECK_AT(mark_x, 3.5F, 2.0F, 33.0F);
    CHILD(0)->scl.x = 2.0F;
    camera_body.ang.y = 0x4000;
    children[0].task.draw(&children[0].task);
    CHECK_AT(mark_at, 31.0F, 2.0F, 3.0F);
    CHECK_AT(mark_x, 31.0F, 2.0F, -2.0F);
    CHILD(0)->flags &= ~FROG_MARK;
    marks = 0;
    children[0].task.draw(&children[0].task);
    CHECK_INT(marks, 0);
}

/* ---- the lure ----------------------------------------------------------- */

TEST(a_near_lure_draws_it_twice)
{
    Float across;

    begin();
    step(34);
    CHECK_FLOAT(VARS(CHILD(0))->time.frame, 33.0F);
    cast(10.1F, 0.0F, 0.0F);
    step(1);
    CHECK_INT(weak, 0);
    cast(9.9F, 0.0F, 0.0F);
    step(1);
    CHECK_INT(weak, 1);
    CHECK_INT(frog_drawn, 1);
    CHECK_FLOAT(CHILD(0)->scl.x, 1.5F);
    /* a known bug: the wait of 120 steps ends as its frame starts over */
    cast(9.9F, 0.0F, 0.0F);
    step(1);
    CHECK_INT(weak, 1);
    cast(1000.0F, 0.0F, 0.0F);
    step(24);
    CHECK_FLOAT(VARS(CHILD(0))->time.frame, 0.0F);
    cast(14.9F, 0.0F, 0.0F); /* its mark reaches farther now */
    step(1);
    CHECK_INT(weak, 2);
    CHECK_INT(frog_drawn, 2);
    CHECK_FLOAT(CHILD(0)->scl.x, 2.0F);
    cast(19.9F, 0.0F, 0.0F);
    step(1);
    CHECK_INT(weak, 3);
    CHECK_INT(frog_drawn, 2);
    /* now it only bobs */
    across = CHILD(0)->pos.x;
    lure_body.pos.x = -5000.0F;
    step(50);
    CHECK_FLOAT(CHILD(0)->pos.x, across);
}

TEST(drawn_it_slows)
{
    Angle phase, up;

    begin();
    step(10);
    frog_drawn = 1;
    phase = frog_phase_across;
    up = frog_phase_up;
    step(10);
    CHECK_INT(frog_phase_across - phase, 80);
    CHECK_INT(frog_phase_up - up, 180);
    frog_drawn = 2;
    phase = frog_phase_across;
    up = frog_phase_up;
    step(10);
    CHECK_INT(frog_phase_across - phase, 0);
    CHECK_INT(frog_phase_up - up, 180);
    frog_phase_up = 91 * 65536 + 5000; /* 91 turns on, it stops */
    step(10);
    CHECK_INT(frog_phase_up, 91 * 65536 + 5000);
}

TEST(only_a_near_lure_hooks_it)
{
    static const struct {
        Float x, y;
        int mode;
        Bool hooked;
    } cases[] = {
        {4.9F, 9.9F, BIG_REEL, TRUE},    {-4.9F, -9.9F, BIG_REEL, TRUE},
        {5.1F, 0.0F, BIG_REEL, FALSE},   {0.0F, 10.1F, BIG_REEL, FALSE},
        {0.0F, -10.1F, BIG_REEL, FALSE}, {0.0F, 0.0F, BIG_REEL + 1, FALSE}};
    int i;

    for (i = 0; i < 6; i++) {
        begin();
        step(5);
        hero.mode = (Sint8)cases[i].mode;
        cast(cases[i].x, cases[i].y, 0.0F);
        step(1);
        CHECK_INT(CHILD(0)->mode, cases[i].hooked ? FROG_HOOKED : FROG_RIDE);
        CHECK_INT(hooks, cases[i].hooked);
        CHECK_INT(strong, cases[i].hooked);
        CHECK_INT(bites, cases[i].hooked);
        CHECK_INT(fights, cases[i].hooked);
        CHECK_INT((CHILD(0)->flags & FROG_MARK) != 0, !cases[i].hooked);
    }
}

/* ---- the fight ---------------------------------------------------------- */

static void begin_hooked(void)
{
    begin();
    step(5);
    cast(0.0F, 0.0F, 0.0F);
    step(1);
    CHECK_INT(CHILD(0)->mode, FROG_HOOKED);
    hook.x = 40.0F;
    hook.y = 50.0F;
    hook.z = 60.0F;
    CHILD(0)->ang.y = 0;
    VARS(CHILD(0))->turn_steps = 100;
}

TEST(hooked_it_sits_at_the_hook_and_swims)
{
    begin_hooked();
    VARS(CHILD(0))->time.frame = 0.0F;
    step(1);
    CHECK_AT(CHILD(0)->pos, 40.0F, 50.0F, 60.0F);
    CHECK_NEAR(njScalor(&swept), 0.1F, 1e-4F);
    CHECK_NEAR(swept.x, -0.1F, 1e-4F);
    step(1);
    CHECK_NEAR(njScalor(&swept), 0.096F, 1e-4F);
    step(11);
    CHECK_NEAR(njScalor(&swept), 0.052F, 1e-4F);
    step(1);
    CHECK_NEAR(njScalor(&swept), 0.048F, 1e-4F);
    step(1);
    CHECK_NEAR(njScalor(&swept), 0.1F, 1e-4F);
    VARS(CHILD(0))->time.frame = 25.0F;
    motion.speed.x = motion.speed.y = motion.speed.z = 0.0F;
    step(1);
    CHECK_NEAR(njScalor(&swept), 0.1F, 1e-4F);
    step(1);
    CHECK_NEAR(njScalor(&swept), 0.2F, 1e-4F);
    VARS(CHILD(0))->time.frame = 45.0F;
    step(1);
    CHECK_NEAR(njScalor(&swept), 0.196F, 1e-4F);
    CHILD(0)->ang.y = 0x4000 + 0x100;
    step(1);
    CHECK_NEAR(swept.x, 0.0F, 1e-4F);
    CHECK(swept.z > 0.19F);
}

TEST(it_turns_toward_its_aim)
{
    begin_hooked();
    motion.aim.y = 0x3000;
    step(1);
    CHECK_INT(CHILD(0)->ang.y, 0x100);
    CHILD(0)->ang.y = 0x5000;
    step(1);
    CHECK_INT(CHILD(0)->ang.y, 0x4f00);
    motion.aim.y = 0xf000;
    CHILD(0)->ang.y = 0;
    step(1);
    CHECK_INT(CHILD(0)->ang.y, 0xff00);
}

TEST(every_120_steps_it_may_kick)
{
    begin_hooked();
    VARS(CHILD(0))->turn_steps = 1;
    step(1);
    CHECK_INT((Uint16)motion.aim.y, 0x8000);
    CHECK_INT(kicks, 0);
    roll_all(0.29F);
    step(119);
    CHECK_INT(kicks, 0);
    step(1);
    CHECK_INT(kicks, 1);
    CHECK_INT((Uint16)motion.aim.y, 0);
    CHECK_INT(fishing_flags, FISHING_KICK);
    CHECK_PTR(VARS(CHILD(0))->action, &frog_kick_action);
    CHECK_FLOAT(VARS(CHILD(0))->time.frame, 1.0F);
    roll_all(0.31F);
    step(119);
    CHECK_INT(fishing_flags, FISHING_KICK);
    step(1);
    CHECK_INT(kicks, 1);
    CHECK_INT(fishing_flags, 0);
    CHECK_PTR(VARS(CHILD(0))->action, &frog_swim_action);
}

TEST(near_him_it_lands_and_the_stage_is_clear)
{
    begin_hooked();
    step(1);
    hero.pos = CHILD(0)->pos;
    hero.pos.x += 20.1F;
    step(1);
    CHECK_INT(clears, 0);
    hero.pos.x -= 0.2F;
    step(1);
    CHECK_INT(clears, 1);
    CHECK_INT(chaos6_frog_caught, TRUE);
    CHECK_INT(fishing_flags, FISHING_GOAL);
    CHECK_INT(CHILD(0)->ang.z, 0x4000);
    CHECK_INT(CHILD(0)->ang.y, 0);
    CHECK_PTR(VARS(CHILD(0))->action, &frog_kick_action);
    CHECK_INT(killed, 0);
    step(1);
    CHECK_INT(killed, 1);
    CHECK_INT(clears, 1);
}

TEST(its_camera_looks_from_the_players_side)
{
    begin();
    step(1);
    CHILD(0)->pos.x = 10.0F;
    CHILD(0)->pos.y = 20.0F;
    CHILD(0)->pos.z = 30.0F;
    hero.pos.x = 10.0F;
    hero.pos.y = 320.0F;
    hero.pos.z = 430.0F;
    chaos6_frog_camera();
    CHECK_AT(view.target, 10.0F, 20.0F, 30.0F);
    CHECK_AT(view.pos, 10.0F, 32.0F, 46.0F);
}
