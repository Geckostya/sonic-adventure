/* modules/al_main/animal.c: the animals loose in a garden */
#include "check.h"

#include "dice.h"

#define rand() dice()
#include "al_main/animal.c"
#undef rand

#include "src/object/objects.h"

struct task_work *camera_work;
static struct task_work camera;
static struct lockon_target record;
static struct alife_entry entry, chao_entry;
static struct unit chao_unit;
static NJS_MOTION moves[4];
static Bool on_screen;
static int cry, cries, sparkles, shown_links;
static NJS_POINT3 sparkle_at;
static Float shown_frame;
static NJS_ACTION *shown;
static Bool landed;

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    CHECK_INT(volume, 0);
    cry = se;
    cries++;
    return 0;
}

void alife_sparkle_create(NJS_POINT3 *pos, Float scale)
{
    sparkles++;
    sparkle_at = *pos;
}

Sint8 enemy_on_screen(NJS_POINT3 *pos)
{
    return on_screen;
}

void enemy_collide(struct task_work *work, struct lockon_target *target)
{
    target->flags &= ~ENEMY_ON_GROUND;
    if (landed) {
        target->flags |= ENEMY_ON_GROUND;
    }
}

struct lockon_target *enemy_alloc_record(struct task *task,
                                         struct task_work *work)
{
    return &record;
}

Angle angle_approach(Angle from, Angle to, Angle step)
{
    Sint16 way = to - from;

    return way > step ? from + step : way < -step ? from - step : to;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    note_draw(action);
    shown = action;
    shown_frame = frame;
}

void draw_action_link(NJS_ACTION_LINK *link, Float ratio)
{
    note_draw(link);
    shown_links++;
    CHECK_FLOAT(ratio, record.blend);
    CHECK_PTR(link->object, record.action->object);
    CHECK_PTR(link->motionlink->motion[0], record.action->motion);
    CHECK_PTR(link->motionlink->motion[1], record.next_action->motion);
    CHECK_FLOAT(link->motionlink->frame[0], record.frame);
    CHECK_FLOAT(link->motionlink->frame[1], record.next_frame);
}

static void begin(int kind, int mode)
{
    int i;

    world_begin();
    memset(&record, 0, sizeof record);
    memset(&entry, 0, sizeof entry);
    SELF->motion = &record.motion;
    SELF->extra = &entry;
    for (i = 0; i < 3; i++) {
        alife_animal_actions[kind][i].action->motion = &moves[i];
        moves[i].nbFrame = 100;
    }
    record.action = alife_animal_actions[kind][0].action;
    camera_work = &camera;
    camera.pos = WORK->pos;
    WORK->tick = kind;
    WORK->mode = mode;
    WORK->submode = 0;
    WORK->timer = 0;
    WORK->flags = CARRY_HOLDABLE;
    memset(&WORK->ang, 0, sizeof WORK->ang);
    place(&WORK->scl, 1.0F, 1.0F, 1.0F);
    VARS(WORK)->behavior[0] = BEHAVE_STAND;
    VARS(WORK)->wait = 100;
    VARS(WORK)->cry_wait = 1000;
    VARS(WORK)->texlist = NULL;
    on_screen = TRUE;
    landed = FALSE;
    frame_step = 1;
    registers = cries = draws = sparkles = 0;
    world_log[0] = 0;
    DICE(0.5);
}

static void steps(int count)
{
    while (count--) {
        animal_step(SELF);
    }
}

TEST(an_animal_is_made_in_the_air)
{
    static const int kinds[][2] = {{0, 0}, {14, 14}, {15, 12}, {-1, 12}};
    NJS_POINT3 pos = {1.0F, 2.0F, 3.0F};
    NJS_VECTOR speed = {4.0F, 5.0F, 6.0F};
    struct task *task;
    int i;

    world_begin();
    for (i = 0; i < 4; i++) {
        alife_animal_create(&pos, &speed, 0x1234, kinds[i][0]);
        task = &MADE(i)->task;
        CHECK_PTR(task->motion, &record.motion);
        CHECK_VEC(task->work->pos, 1.0F, 2.0F, 3.0F, 0.0F);
        CHECK_VEC(record.motion.speed, 4.0F, 5.0F, 6.0F, 0.0F);
        CHECK_INT(task->work->ang.y, 0x1234);
        CHECK_INT(task->work->tick, kinds[i][1]);
        CHECK_INT(task->work->mode, ANIMAL_THROWN);
    }
    task->work->flags = ANIMAL_HANDLED;
    task->step(task);
    CHECK_PTR(task->step, animal_step);
    CHECK_INT(task->work->flags & ANIMAL_HANDLED, 0);
    CHECK_INT(record.flags, ENEMY_KEEP_ON_LEDGE | ENEMY_SHADOW);
    CHECK_PTR(record.action, &mogu_action);
    CHECK_PTR(VARS(task->work)->texlist, &mogu_texlist);
    CHECK_INT(task->work->collision->count, 2);
    CHECK_INT(stub_calls("alife_entry_add"), 1);
    CHECK_INT(stub_calls("carry_set_kind"), 1);
    CHECK_INT(stub_calls("enemy_set_home"), 1);
    task->destructor(task);
}

/* what a choice at chance gives a kind, from behavior was */
static int choice(int kind, double chance, int was)
{
    begin(kind, ANIMAL_LOOSE);
    VARS(WORK)->behavior[0] = was;
    VARS(WORK)->wait = 1;
    DICE(chance, 0.5);
    animal_wander(SELF, &record);
    CHECK_INT(VARS(WORK)->wait, 48 + 16);
    return VARS(WORK)->behavior[0];
}

TEST(a_walker_chooses_at_even_odds)
{
    CHECK_INT(choice(ANIMAL_GORI, 0.33, BEHAVE_WALK), BEHAVE_STAND);
    CHECK_INT(choice(ANIMAL_LION, 0.34, 0), BEHAVE_WALK);
    CHECK_INT(choice(ANIMAL_ZOU, 0.66, 0), BEHAVE_WALK);
    CHECK_INT(choice(ANIMAL_MOGU, 0.67, 0), BEHAVE_WALK_BACK);
    CHECK_INT(choice(ANIMAL_MOGU, 0.9999, 0), BEHAVE_WALK_BACK);
    CHECK_INT(choice(ANIMAL_GOMA, 0.25, BEHAVE_WALK), BEHAVE_STAND);
    CHECK_INT(choice(ANIMAL_BANB, 0.26, 0), BEHAVE_WALK);
    CHECK_INT(choice(ANIMAL_USA, 0.51, 0), BEHAVE_WALK_BACK);
    CHECK_INT(choice(ANIMAL_USA, 0.76, 0), BEHAVE_STAND); /* after a hop */
    CHECK_FLOAT(record.motion.accel.y, 0.5F);
    begin(ANIMAL_GORI, ANIMAL_LOOSE);
    VARS(WORK)->wait = 2;
    VARS(WORK)->behavior[0] = BEHAVE_WALK;
    DICE(0.0);
    animal_wander(SELF, &record);
    CHECK_INT(VARS(WORK)->behavior[0], BEHAVE_WALK);
    CHECK_INT(VARS(WORK)->wait, 1);
}

static int flight(int kind, double chance, int wait)
{
    begin(kind, ANIMAL_LOOSE);
    VARS(WORK)->behavior[0] = BEHAVE_STAND;
    VARS(WORK)->wait = wait;
    DICE(chance);
    animal_wander(SELF, &record);
    return VARS(WORK)->behavior[0];
}

TEST(a_bird_chooses_each_sixteen_steps)
{
    CHECK_INT(flight(ANIMAL_KUJA, 0.09, 17), BEHAVE_FLY);
    CHECK_INT(flight(ANIMAL_TUBA, 0.11, 33), BEHAVE_FLY_BACK);
    CHECK_INT(flight(ANIMAL_OUM, 0.21, 1), BEHAVE_GLIDE);
    CHECK_FLOAT(record.motion.accel.y, 0.045F);
    CHECK_INT(flight(ANIMAL_OUM, 0.26, 1), BEHAVE_STAND);
    CHECK_INT(flight(ANIMAL_KUJA, 0.09, 16), BEHAVE_STAND);
    CHECK_INT(flight(ANIMAL_KUJA, 0.09, -15), BEHAVE_FLY);
}

static void behave(int kind, int behavior, Angle yaw)
{
    begin(kind, ANIMAL_LOOSE);
    VARS(WORK)->behavior[0] = behavior;
    WORK->ang.y = yaw;
    place(&record.motion.speed, 1.0F, 0.0F, 2.0F);
    animal_wander(SELF, &record);
}

TEST(a_walk_pushes_ahead_and_turns)
{
    behave(ANIMAL_GOMA, BEHAVE_WALK, 0x4000);
    CHECK_VEC(record.motion.accel, 0.048F, 0.0F, -0.02F, 1e-6F);
    CHECK_INT(WORK->ang.y, 0x4180);
    behave(ANIMAL_GOMA, BEHAVE_WALK_BACK, 0x8000);
    CHECK_VEC(record.motion.accel, -0.01F, 0.0F, -0.048F, 1e-6F);
    CHECK_INT(WORK->ang.y, 0x7e80);
    behave(ANIMAL_USA, BEHAVE_WALK, 0x4000);
    CHECK_VEC(record.motion.accel, 0.01F, 0.0F, -0.02F, 1e-6F);
    behave(ANIMAL_USA, BEHAVE_WALK, 0x8000);
    CHECK_VEC(record.motion.accel, -0.01F, 0.0F, -0.01F, 1e-6F);
}

TEST(a_flight_bobs_half_the_time)
{
    behave(ANIMAL_KUJA, BEHAVE_FLY, 0x4000);
    CHECK_VEC(record.motion.accel, 0.01F, 0.045F, -0.04F, 1e-6F);
    CHECK_INT(WORK->ang.y, 0x4180);
    behave(ANIMAL_KUJA, BEHAVE_FLY_BACK, 0x8000);
    CHECK_VEC(record.motion.accel, -0.02F, 0.045F, -0.01F, 1e-6F);
    CHECK_INT(WORK->ang.y, 0x7e80);
    VARS(WORK)->behavior[0] = BEHAVE_FLY;
    VARS(WORK)->wait = -47; /* -48 * 1024 is a quarter turn */
    DICE(0.9);
    animal_wander(SELF, &record);
    CHECK_NEAR(record.motion.accel.y, 0.055F, 1e-6F);
}

TEST(it_falls_and_slows_on_the_ground)
{
    begin(ANIMAL_GOMA, ANIMAL_LOOSE);
    place(&record.motion.speed, 1.0F, 0.0F, 2.0F);
    record.motion.accel.x = 0.5F;
    steps(1);
    CHECK_VEC(WORK->pos, 11.5F, 19.95F, 32.0F, 1e-5F);
    CHECK_VEC(record.motion.accel, 0.0F, 0.0F, 0.0F, 0.0F);
    landed = TRUE;
    steps(1);
    CHECK_VEC(record.motion.speed, 1.05F, -0.1F, 1.4F, 1e-5F);
    CHECK_INT(registers, 2);
}

TEST(once_handled_it_goes_out_of_sight)
{
    begin(ANIMAL_GOMA, ANIMAL_LOOSE);
    WORK->flags = 0;
    WORK->timer = 201;
    steps(1);
    CHECK_LOG("%s", "");
    on_screen = FALSE;
    WORK->timer = 200;
    steps(1);
    CHECK_LOG("%s", "");
    steps(1);
    CHECK_LOG("kill;");
    CHECK_INT(stub_calls("alife_entry_remove"), 1);
    begin(ANIMAL_GOMA, ANIMAL_LOOSE);
    on_screen = FALSE;
    WORK->timer = 500;
    steps(1);
    CHECK_LOG("%s", "");
}

/* each mode's hands: a Chao's come before the player's */
TEST(hands_take_it_loose_or_thrown)
{
    int mode;

    for (mode = ANIMAL_LOOSE; mode <= ANIMAL_THROWN; mode++) {
        begin(ANIMAL_PEN, mode);
        record.motion.speed.x = 5.0F;
        WORK->flags |= CARRY_HELD;
        steps(1);
        CHECK_INT(WORK->mode, ANIMAL_HELD);
        CHECK_INT(WORK->submode, 0);
        CHECK_INT(registers, 0);
        begin(ANIMAL_PEN, mode);
        record.motion.speed.x = 5.0F;
        WORK->flags |= CARRY_HELD;
        entry.flags = ENTRY_HELD;
        steps(1);
        CHECK_INT(WORK->mode, ANIMAL_HELD_BY_CHAO);
        CHECK_INT(registers, 0);
    }
}

TEST(a_throw_settles)
{
    begin(ANIMAL_PEN, ANIMAL_THROWN);
    entry.held = &chao_entry;
    WORK->ang.x = WORK->ang.z = 5;
    place(&record.motion.speed, 2.0F, 0.05F, 0.0F);
    landed = TRUE;
    steps(1);
    CHECK_PTR(entry.held, NULL);
    CHECK_INT(WORK->ang.x | WORK->ang.z, 0);
    CHECK_FLOAT(record.motion.speed.x, 1.4F);
    CHECK_FLOAT(SPEED(&record), 0.9F);
    CHECK_INT(registers, 1);
    record.motion.speed.x = 0.1F;
    record.motion.speed.y = 0.05F;
    steps(1);
    CHECK_INT(WORK->mode, ANIMAL_LOOSE);
    CHECK_INT(WORK->submode, 0);
    begin(ANIMAL_PEN, ANIMAL_THROWN);
    record.motion.speed.x = 9.0F;
    WORK->timer = 200;
    steps(1);
    CHECK_INT(WORK->mode, ANIMAL_THROWN);
    steps(1);
    CHECK_INT(WORK->mode, ANIMAL_LOOSE);
}

TEST(held_it_turns_with_the_player)
{
    begin(ANIMAL_PEN, ANIMAL_HELD);
    WORK->flags |= CARRY_HELD;
    entry.held = &chao_entry;
    PLAYER(0)->ang.y = 0x1000;
    steps(1);
    CHECK_PTR(entry.held, NULL);
    CHECK_PTR(record.action, &pen_held_action);
    CHECK_FLOAT(SPEED(&record), 0.5F);
    CHECK_INT(WORK->ang.y, 0x800);
    CHECK_INT(WORK->timer, 2);
    steps(20);
    CHECK_INT(WORK->ang.y, 0x3000);
    PLAYER(0)->ang.y = 0x8000;
    steps(1);
    CHECK_INT(WORK->ang.y, 0x4000 - 0x8000);
    CHECK_INT(registers, 0);
}

TEST(a_chao_takes_it_from_the_player)
{
    begin(ANIMAL_PEN, ANIMAL_HELD);
    WORK->flags |= CARRY_HELD;
    PLAYER(0)->flags = PLAYER_HOLDING | 1;
    their_records[0].held = SELF;
    entry.flags = ENTRY_HELD;
    steps(1);
    CHECK_INT(PLAYER(0)->flags, 1);
    CHECK_PTR(their_records[0].held, NULL);
    CHECK_INT(WORK->flags, CARRY_HOLDABLE);
    CHECK_INT(WORK->mode, ANIMAL_HELD_BY_CHAO);
}

TEST(let_go_it_flies_no_faster_than_two)
{
    begin(ANIMAL_PEN, ANIMAL_HELD);
    place(&record.motion.speed, 6.0F, 0.0F, 8.0F);
    steps(1);
    CHECK_INT(WORK->mode, ANIMAL_THROWN);
    CHECK_VEC(record.motion.speed, 1.2F, 0.0F, 1.6F, 1e-5F);
    begin(ANIMAL_PEN, ANIMAL_HELD);
    place(&record.motion.speed, 1.9F, 0.0F, 0.0F);
    steps(1);
    CHECK_FLOAT(record.motion.speed.x, 1.9F);
}

TEST(a_chao_s_animal_turns_with_it_and_is_done_with_once_let_go)
{
    begin(ANIMAL_PEN, ANIMAL_HELD_BY_CHAO);
    unit_init(&chao_unit);
    chao_entry.task = &chao_unit.task;
    chao_unit.body.work.ang.y = 0x7000;
    entry.held = &chao_entry;
    entry.flags = ENTRY_HELD;
    steps(1);
    CHECK_PTR(record.action, &pen_chao_held_action);
    CHECK_INT(WORK->flags & CARRY_HOLDABLE, 0);
    CHECK_INT(WORK->ang.y, 0x800);
    CHECK_INT(entry.flags, 0);
    WORK->timer = 30;
    entry.flags = ENTRY_HELD;
    steps(1);
    CHECK_INT(WORK->ang.y, 0x3000);
    entry.flags = ENTRY_HELD;
    entry.held = NULL;
    steps(1);
    CHECK_INT(WORK->ang.y, 0x3000);
    CHECK_INT(WORK->mode, ANIMAL_HELD_BY_CHAO);
    steps(1);
    CHECK_INT(WORK->mode, ANIMAL_THROWN);
    CHECK_INT(WORK->flags & ANIMAL_HANDLED, ANIMAL_HANDLED);
}

TEST(it_glitters_until_a_chao_has_held_it)
{
    begin(ANIMAL_PEN, ANIMAL_LOOSE);
    VARS(WORK)->cry_wait = 33;
    DICE(0.25);
    steps(1);
    CHECK_INT(sparkles, 1);
    CHECK_VEC(sparkle_at, 10.0F, 22.65F, 32.0F, 1e-3F);
    steps(31);
    CHECK_INT(sparkles, 1);
    steps(1);
    CHECK_INT(sparkles, 2);
    begin(ANIMAL_PEN, ANIMAL_LOOSE);
    WORK->flags |= ANIMAL_HANDLED;
    VARS(WORK)->cry_wait = 33;
    steps(1);
    CHECK_INT(sparkles, 0);
}

TEST(it_cries_now_and_then)
{
    begin(ANIMAL_KUJA, ANIMAL_LOOSE);
    VARS(WORK)->cry_wait = 1;
    steps(1);
    CHECK_INT(cries, 0);
    DICE(0.5);
    steps(1);
    CHECK_INT(cries, 1);
    CHECK_INT(cry, 639);
    CHECK_INT(VARS(WORK)->cry_wait, 720);
}

TEST(its_action_wraps_on_a_frame_s_first_step)
{
    begin(ANIMAL_PEN, ANIMAL_LOOSE);
    SPEED(&record) = 0.9F;
    record.frame = 98.6F;
    animal_play(&record);
    CHECK_FLOAT(record.frame, 98.6F);
    frame_step = 0;
    animal_play(&record);
    CHECK_NEAR(record.frame, 99.5F, 1e-4F);
    animal_play(&record);
    CHECK_NEAR(record.frame, 0.4F, 1e-4F);
    record.frame = 99.1F;
    animal_play(&record); /* 100 exactly, or a rounding from it */
    CHECK(record.frame < 100.0F);
}

TEST(a_blend_gives_way_to_the_next_action)
{
    begin(ANIMAL_PEN, ANIMAL_LOOSE);
    frame_step = 0;
    record.flags = ENEMY_BLENDING | ENEMY_SHADOW;
    record.next_action = &pen_held_action;
    record.next_frame = 7.0F;
    record.frame = 3.0F;
    record.blend_speed = 0.5F;
    animal_play(&record);
    animal_play(&record);
    CHECK_FLOAT(record.blend, 1.0F);
    CHECK_FLOAT(record.frame, 3.0F);
    animal_draw(SELF);
    CHECK_INT(shown_links, 1);
    animal_play(&record);
    CHECK_PTR(record.action, &pen_held_action);
    CHECK_FLOAT(record.frame, 7.0F);
    CHECK_FLOAT(record.blend, 0.0F);
    CHECK_INT(record.flags, ENEMY_SHADOW);
    animal_draw(SELF);
    CHECK_INT(shown_links, 1);
    CHECK_PTR(shown, &pen_held_action);
    CHECK_FLOAT(shown_frame, 7.0F);
}

TEST(it_shows_near_the_camera)
{
    begin(ANIMAL_PEN, ANIMAL_LOOSE);
    WORK->ang.y = 0x4000;
    place(&WORK->scl, 2.0F, 0.5F, 9.0F);
    animal_draw(SELF);
    CHECK_INT(draws, 1);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 1e-5F);
    CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -2.4F, 1e-5F);
    CHECK_VEC(drawn[0].y, 0.0F, 0.6F, 0.0F, 1e-5F);
    CHECK_VEC(drawn[0].z, 2.4F, 0.0F, 0.0F, 1e-5F);
    CHECK_POPPED();
    camera.pos.x = 150.0F;
    animal_draw(SELF);
    CHECK_INT(draws, 2);
    camera.pos.x = 150.1F;
    animal_draw(SELF);
    camera.pos.x = 10.0F;
    out_of_view = TRUE;
    animal_draw(SELF);
    CHECK_INT(draws, 2);
    CHECK_INT(stub_calls("enemy_spring_scale"), 4);
}
