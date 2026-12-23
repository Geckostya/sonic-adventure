/* modules/b_chaos7/axel.c: the fight's own dash panel */
#include "check.h"

#include <ninja.h>

#include "b_chaos7/axel.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static NJS_MOTION motion;
static struct player record;
static struct task_work hero;
static struct task hero_task;
static struct collision_work touch;
static struct task parent;
static Bool leaves, editing;
static int tries, draws, labels, sends, sounds, sent_steps;
static NJS_VECTOR sent;
static Float frame_drawn;
static NJS_POINT3 at, side;

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_PTR(task, &children[0].task);
    CHECK_FLOAT(range, 4010.0F * 4010.0F);
    tries++;
    return leaves;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    return editing;
}

void njPrintC(Int loc, const char *s)
{
    (void)loc;
    CHECK_INT(s[0], '>');
    labels++;
}

void njPrintF(Int loc, Float val, Int digit)
{
    (void)loc;
    CHECK(val == 4.0F || val == 60.0F);
    CHECK_INT((int)digit, 2);
    labels++;
}

Bool texture_set_regular(void)
{
    return TRUE;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    CHECK_PTR(action, &dash_panel_action);
    frame_drawn = frame;
    at = placed(0.0F, 0.0F, 0.0F);
    side = placed(1.0F, 0.0F, 0.0F);
    draws++;
}

struct player *player_get(Uint8 player)
{
    CHECK_INT(player, 1);
    return &record;
}

void player_send_flying(Uint8 player, NJS_VECTOR *speed, const Angle *ang,
                        Sint16 steps)
{
    CHECK_INT(player, 1);
    CHECK_INT(ang[0], 1);
    CHECK_INT(ang[1], 0x4000);
    CHECK_INT(ang[2], 3);
    sent = *speed;
    sent_steps = steps;
    sends++;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(se, 699);
    CHECK_INT(id + priority + volume, 0);
    sounds++;
    return 0;
}

static void begin(Float speed, Float steps)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&record, 0, sizeof record);
    memset(&hero, 0, sizeof hero);
    memset(&touch, 0, sizeof touch);
    motion.nbFrame = 10;
    dash_panel_action.motion = &motion;
    record.speed.x = 2.0F;
    record.speed.y = 0.5F;
    PLAYER_VARS(&hero)->player = 1;
    hero_task.work = &hero;
    player_work[1] = &hero;
    touch.owner = &hero_task;
    touch.kind = COLLISION_PLAYER;
    leaves = editing = FALSE;
    edit_mode = 0;
    tries = draws = labels = sends = sounds = 0;
    task_create(TASK_WORK, 1, chaos7_axel_panel_step);
    CHILD(0)->ang.x = 1;
    CHILD(0)->ang.y = 0x4000;
    CHILD(0)->ang.z = 3;
    CHILD(0)->pos.x = 10.0F;
    CHILD(0)->scl.x = speed;
    CHILD(0)->scl.y = steps;
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

TEST(its_fields_add_to_its_speed_and_wait)
{
    begin(1.5F, -20.5F);
    step(1);
    CHECK_FLOAT(CHILD(0)->scl.x, 5.5F);
    CHECK_FLOAT(CHILD(0)->scl.y, 39.5F);
    begin(-9.0F, -99.0F);
    step(1);
    CHECK_FLOAT(CHILD(0)->scl.x, 0.0F);
    CHECK_FLOAT(CHILD(0)->scl.y, 0.0F);
    CHECK_INT(draws, 0);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(killed, 1);
}

TEST(its_arrows_run)
{
    int i;

    begin(0.0F, 0.0F);
    step(1);
    for (i = 0; i < 21; i++) {
        step(1);
        CHECK_FLOAT(frame_drawn, (Float)(i % 10));
    }
    CHECK_INT(registered, 21);
    CHILD(0)->ang.x = CHILD(0)->ang.z = 0;
    step(1);
    CHECK_AT(at, 10.0F, 0.0F, 0.0F);
    CHECK_AT(side, 10.0F, 0.0F, 1.0F); /* it faces back */
    CHILD(0)->mode = AXEL_IDLE;
    step(1);
    CHECK_INT(registered, 22);
}

TEST(it_sends_a_player_on_the_ground)
{
    begin(1.0F, 0.5F);
    step(1);
    children[0].collision.hit = &touch;
    hero.flags = PLAYER_ON_LAND;
    step(1);
    CHECK_INT(sends, 0);
    children[0].collision.flags = COLLISION_HIT;
    touch.kind = COLLISION_ENEMY;
    step(1);
    CHECK_INT(sends, 0);
    touch.kind = COLLISION_PLAYER;
    hero.flags = 0;
    step(1);
    CHECK_INT(sends, 0);
    hero.flags = PLAYER_ON_LAND;
    step(1);
    CHECK_INT(sends, 1);
    CHECK_INT(sounds, 1);
    CHECK_AT(sent, 7.0F, 0.5F, 0.0F);
    CHECK_INT(sent_steps, 61);
    CHECK_FLOAT(record.speed.x, 2.0F);
}

/* on the console a wait reads as 0, so it sent him each step. here a small
 * number stays one, and the wait holds */
TEST(it_waits_before_it_sends_him_again)
{
    begin(0.0F, 0.0F);
    step(1);
    children[0].collision.hit = &touch;
    children[0].collision.flags = COLLISION_HIT;
    hero.flags = PLAYER_ON_LAND;
    step(60);
    CHECK_INT(sends, 1);
    step(1);
    CHECK_INT(sends, 2);
}

TEST(it_leaves_unless_it_is_a_child)
{
    begin(0.0F, 0.0F);
    leaves = TRUE;
    step(1);
    CHECK_INT(CHILD(0)->mode, AXEL_INIT);
    children[0].task.parent = &parent;
    step(1);
    CHECK_INT(CHILD(0)->mode, AXEL_RUN);
    CHECK_INT(tries, 1);
}

TEST(the_editor_shows_it)
{
    begin(0.0F, 0.0F);
    edit_mode = 1;
    step(1);
    CHECK_INT(draws, 1);
    CHECK_INT(labels, 0);
    editing = TRUE;
    step(1);
    CHECK_INT(draws, 2);
    CHECK_INT(labels, 8);
    CHECK_INT(CHILD(0)->mode, AXEL_INIT);
}
