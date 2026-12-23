/* modules/b_chaos6/eggman.c: Eggman's flight over the deck, and the bombs he
 * drops */
#include "check.h"

#include <ninja.h>

#include "b_chaos6/eggman.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static struct task_work hero, body;
static struct chaos_form form;
static Bool paused;
static int character, draws, shadows, sounds, voices;
static NJS_POINT3 at, front;

Bool chaos6_bombs_paused(void)
{
    return paused;
}

void chaos6_bomb_step(struct task *task)
{
    (void)task;
}

Float chaos_distance_across(NJS_POINT3 *from, NJS_POINT3 *to)
{
    Float x = from->x - to->x;
    Float z = from->z - to->z;

    return njSqrt((x * x) + (z * z));
}

int get_character(void)
{
    return character;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task;

    CHECK_PTR(parent, &children[0].task);
    CHECK(step == chaos6_bomb_step);
    task = task_create(flags, 1, step);
    if (task != NULL) {
        task->parent = parent;
    }
    return task;
}

void task_step_children(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(se, 395);
    CHECK_INT(id + priority, 0);
    CHECK_INT(volume, 127);
    sounds++;
    return 0;
}

void stream_request_voice(int voice)
{
    CHECK_INT(voice, 175);
    voices++;
}

Float shadow_draw(struct task_work *work, Float scale)
{
    CHECK_PTR(work, CHILD(0));
    CHECK_FLOAT(scale, 1.2F);
    shadows++;
    return 0.0F;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object,
              draws & 1 ? &chaos6_eggmobile_object : &chaos6_eggman_object);
    at = placed(0.0F, 0.0F, 0.0F);
    front = placed(0.0F, 0.0F, 1.0F);
    draws++;
}

static void begin(void)
{
    children_begin();
    roll_all(0.0F);
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(&body, 0, sizeof body);
    form.center.x = 100.0F;
    form.center.y = 5.0F;
    form.center.z = 300.0F;
    chaos_params = &form;
    hero.pos.x = 1100.0F;
    hero.pos.y = 750.0F;
    hero.pos.z = 300.0F;
    body.mode = BOSS_CHASE;
    body.pos.x = -5000.0F;
    boss_work = &body;
    player_work[0] = &hero;
    character = CHARACTER_SONIC;
    chaos6_bomb_count = 0;
    chaos6_hint_waiting = FALSE;
    edit_mode = 0;
    paused = FALSE;
    draws = shadows = sounds = voices = 0;
    task_create(TASK_WORK | TASK_MOTION, 1, chaos6_eggman_step);
    STEP_CHILD(0);
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* he chases from (100, y, 300) */
static void begin_chasing(Float y)
{
    begin();
    CHILD(0)->pos.y = y;
    CHILD(0)->mode = EGGMAN_AIM;
    step(1);
    CHECK_INT(CHILD(0)->mode, EGGMAN_CHASE);
}

TEST(he_comes_down_over_the_center)
{
    begin();
    CHECK_AT(CHILD(0)->pos, 100.0F, 844.0F, 300.0F);
    CHECK_INT(draws, 0);
    step(1);
    CHECK_FLOAT(CHILD(0)->pos.y, 842.5F);
    CHECK_AT(at, 100.0F, 842.5F, 300.0F);
    CHECK_AT(front, 101.0F, 842.5F, 300.0F);
    CHECK_INT(draws, 2);
    CHECK_INT(shadows, 1);
    step(45);
    CHECK_INT(CHILD(0)->mode, EGGMAN_DESCEND);
    step(1);
    CHECK_FLOAT(CHILD(0)->pos.y, 774.0F);
    CHECK_INT(CHILD(0)->mode, EGGMAN_AIM);
}

TEST(he_turns_a_little_toward_the_player_each_step)
{
    begin();
    hero.pos.x = 100.0F;
    hero.pos.z = 900.0F;
    step(3);
    CHECK_INT(CHILD(0)->ang.y, 3 * 0x222);
    step(60);
    CHECK_INT(CHILD(0)->ang.y, 0x4000);
}

TEST(he_holds_still_for_the_editor_and_the_boss)
{
    begin();
    edit_mode = 1;
    step(5);
    edit_mode = 0;
    body.mode = BOSS_START;
    step(5);
    CHECK_FLOAT(CHILD(0)->pos.y, 844.0F);
    CHECK_INT(draws, 0);
}

TEST(a_chase_lasts_44_steps_or_more)
{
    int i;

    for (i = 0; i < 2; i++) {
        int count;

        begin();
        CHILD(0)->pos.y = 774.0F;
        CHILD(0)->mode = EGGMAN_AIM;
        roll_all((Float)i * 0.5F);
        step(1);
        for (count = 0; CHILD(0)->mode == EGGMAN_CHASE; count++) {
            step(1);
        }
        CHECK_INT(count, i ? 74 : 44);
        CHECK_NEAR(CHILD(0)->pos.x, 100.0F + (1.5F * (Float)count), 1e-2F);
        CHECK_NEAR(CHILD(0)->pos.z, 300.0F, 1e-2F);
        CHECK_INT(CHILD(0)->mode, EGGMAN_AIM);
    }
}

TEST(he_keeps_his_heading_until_he_aims_again)
{
    begin_chasing(774.0F);
    hero.pos.x = 100.0F;
    hero.pos.z = -900.0F;
    step(10);
    CHECK_AT(CHILD(0)->pos, 115.0F, 774.0F, 300.0F);
}

TEST(near_the_player_he_climbs_clear)
{
    begin_chasing(780.0F);
    hero.pos.x = 100.0F + 1.5F + 29.9F;
    hero.pos.y = 770.0F;
    CHILD(0)->pos.x = 100.0F;
    children[0].motion.speed.x = 0.0F;
    step(1);
    CHECK_FLOAT(CHILD(0)->pos.y, 778.0F); /* 31.4 off, he sinks */
    hero.pos.x = 129.9F;
    step(1);
    CHECK_FLOAT(CHILD(0)->pos.y, 781.0F);
    step(3);
    CHECK_FLOAT(CHILD(0)->pos.y, 790.0F); /* 20 above him, he stays */
    hero.pos.x = 900.0F;
    step(20);
    CHECK_FLOAT(CHILD(0)->pos.y, 774.0F);
    hero.pos.x = 100.0F;
    hero.pos.y = 900.0F;
    children[0].motion.speed.x = 0.0F;
    CHILD(0)->mode = EGGMAN_CHASE;
    VARS(CHILD(0))->chase = 1000;
    step(40);
    CHECK_FLOAT(CHILD(0)->pos.y, 844.0F);
}

TEST(he_climbs_from_the_boss_and_comes_back)
{
    begin_chasing(774.0F);
    body.pos.x = 100.0F + 1.5F + 50.1F;
    body.pos.z = 300.0F;
    step(1);
    CHECK_INT(CHILD(0)->mode, EGGMAN_CHASE);
    step(1);
    CHECK_INT(CHILD(0)->mode, EGGMAN_ASCEND);
    step(1);
    CHECK_FLOAT(CHILD(0)->pos.y, 776.0F);
    step(34);
    CHECK_INT(CHILD(0)->mode, EGGMAN_FLY);
    CHECK_FLOAT(CHILD(0)->pos.x, 103.0F);
    step(1);
    CHECK_FLOAT(CHILD(0)->pos.x, 104.5F); /* he flies the way he faces */
    body.pos.x = -5000.0F;
    step(179);
    CHECK_INT(CHILD(0)->mode, EGGMAN_FLY);
    step(1);
    CHECK_INT(CHILD(0)->mode, EGGMAN_DESCEND);
    CHECK_FLOAT(CHILD(0)->pos.y, 844.0F);
}

TEST(he_stays_up_by_the_boss_or_while_he_is_busy)
{
    begin_chasing(774.0F);
    paused = TRUE;
    step(1);
    CHECK_INT(CHILD(0)->mode, EGGMAN_ASCEND);
    step(35 + 300);
    CHECK_INT(CHILD(0)->mode, EGGMAN_FLY);
    CHECK_INT(sounds, 0);
    paused = FALSE;
    body.pos = CHILD(0)->pos;
    step(1);
    CHECK_INT(CHILD(0)->mode, EGGMAN_FLY);
    body.pos.x = -5000.0F;
    step(1);
    CHECK_INT(CHILD(0)->mode, EGGMAN_DESCEND);
}

TEST(he_drops_a_bomb_every_121_steps)
{
    int drops = 0, count;

    begin_chasing(774.0F);
    roll_all(0.999F); /* chases of 103 steps */
    for (count = 0; drops < 2; count++) {
        step(1);
        if (sounds > drops) {
            drops++;
            CHECK_FLOAT(CHILD(drops)->pos.x, CHILD(0)->pos.x);
            CHECK_FLOAT(CHILD(drops)->pos.y, 774.0F);
            CHECK_INT(BOMB_VARS(CHILD(drops))->slot[0], -1);
        }
        CHECK(count < 400);
    }
    /* the steps he aims in don't count, nor those that end a chase */
    CHECK(count > 242 && count < 252);
    CHECK_INT(voices, 2);
    chaos6_hint_waiting = TRUE;
    chaos6_eggman_drop_bomb();
    CHECK_INT(sounds, 3);
    CHECK_INT(voices, 2);
}

TEST(on_high_he_drops_them_too)
{
    begin();
    CHILD(0)->mode = EGGMAN_FLY;
    eggman_away = -1000;
    step(120);
    CHECK_INT(sounds, 0);
    step(1);
    CHECK_INT(sounds, 1);
    step(121);
    CHECK_INT(sounds, 2);
}

TEST(some_bombs_never_drop)
{
    begin();
    character = CHARACTER_KNUCKLES;
    chaos6_eggman_drop_bomb();
    character = CHARACTER_SONIC;
    body.mode = BOSS_START;
    chaos6_eggman_drop_bomb();
    body.mode = BOSS_CHASE;
    chaos6_bomb_count = 6;
    chaos6_eggman_drop_bomb();
    chaos6_bomb_count = 5;
    no_tasks = TRUE;
    chaos6_eggman_drop_bomb();
    CHECK_INT(sounds, 0);
    CHECK_INT(made, 1);
    no_tasks = FALSE;
    chaos6_eggman_drop_bomb();
    CHECK_INT(sounds, 1);
}
