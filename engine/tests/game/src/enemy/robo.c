/* src/enemy/robo.c: the robo, its grabber, and the grabber's beam */
#include <stdlib.h>

static int randoms[8];
static int random_count, random_next;

static int test_rand(void)
{
    return random_count == 0 ? 0 : randoms[random_next++ % random_count];
}

#include "check.h"

#define rand test_rand
#include "enemy/enemy.c"
#include "enemy/robo.c"
#undef rand

#define SOUND_RULES                                                            \
    {SE_RISE, 1, 1, 0}, {SE_GRABBER_CHASE, 1, 1, 0},                           \
        {SE_GRABBER_HOLD, 1, 1, 0}, {SE_HOVER, 1, 1, 0}, {SE_SWOOP, 1, 1, 0}
#include "src/enemy/enemies.h"

static struct task_motion player_moves;
static Bool jumped;

enum player_jump player_jump_pressed(struct task_work *of, struct player *own)
{
    CHECK_PTR(of, &players[0]);
    CHECK_PTR(own, &player_zero);
    return jumped;
}

static int caught, caught_mode;

void player_set_mode(Uint8 player, Uint8 mode)
{
    caught = player;
    caught_mode = mode;
}

static struct dust_params trail;
static int trails;

void panlight_create(struct dust_params *params)
{
    CHECK_PTR(params, &robo_trail_puff);
    trail = *params;
    trails++;
}

static int blend_modes[2], sprite_flags;

void njColorBlendingMode(Int target, Int mode)
{
    blend_modes[target] = mode;
}

void njDrawSprite3D(NJS_SPRITE *sprite, Int n, Uint32 attr)
{
    sprite_flags = (int)attr;
    draw_note(sprite, (Float)n);
}

static NJS_MATERIAL grabber_materials[6]; /* one more than the model has */
static NJS_OBJECT action_object;
static NJS_MOTION action_motion;

static void data_setup(void)
{
    robo_grabber_model->mats = grabber_materials;
    robo_action.object = &action_object;
    robo_action.motion = &action_motion;
    player_motion[0] = &player_moves;
    player_moves.record = &player_zero;
    player_zero.consts.trot_speed = 1.0F;
    jumped = FALSE;
    caught = caught_mode = -1;
    trails = 0;
}

#define GRABBER (&tasks[0])
#define GRAB (&works[0])
#define GRAB_RECORD LOCKON_TARGET(&tasks[0])

/* a robo and its grabber at the origin, far above the ground */
static void start(void)
{
    world_setup();
    data_setup();
    place(&work.scl, 1.0F, 1.0F, 1.0F);
    robo_init(&self);
    task_step_children(&self);
    place(&work.pos, 0.0F, 0.0F, 0.0F);
    place(&GRAB->pos, 0.0F, 0.0F, 0.0F);
    record->ground.sides[SIDE_BELOW].level = -FAR_OFF;
    GRAB_RECORD->ground.sides[SIDE_BELOW].level = -FAR_OFF;
    TASK_TIMER(&work) = 0;
    TASK_TIMER(GRAB) = 0;
    LIFT(record) = 0.0F;
    draws = 0;
}

static void enter(int mode)
{
    start();
    work.mode = (Sint8)mode;
}

static void step(void)
{
    draws = registers = sounds = puff_count = trails = 0;
    self.step(&self);
}

static void step_grabber(void)
{
    draws = registers = sounds = puff_count = 0;
    GRABBER->step(GRABBER);
}

TEST(a_robo_starts)
{
    int cruising;

    for (cruising = 0; cruising < 2; cruising++) {
        world_setup();
        data_setup();
        grabber_materials[1].attr_texId = 7;
        grabber_materials[4].attr_texId = 9;
        grabber_materials[5].attr_texId = 0x5a5a5a;
        random_count = 2;
        randoms[0] = UNIT / 2;
        randoms[1] = UNIT / 4;
        floor_y = 100.0F;
        place(&work.pos, 1.0F, 2.0F, 3.0F);
        place(&work.scl, cruising ? -0.1F : 0.0F, 1.0F, 1.0F);
        work.ang.y = 0x1234;
        work.timer = work.tick = 9;
        robo_init(&self);
        CHECK_INT(collision.kind, COLLISION_ENEMY);
        CHECK_INT(collision.count, 2);
        CHECK_INT(own_shapes[0].flags & SHAPE_OFF, 0);
        CHECK_INT(own_shapes[1].flags, robo_shapes[1].flags | SHAPE_OFF);
        CHECK_INT(own_shapes[2].flags, 0);
        CHECK_INT(work.mode, cruising ? ROBO_CRUISE : ROBO_HOVER);
        CHECK_INT(work.submode, 1);
        CHECK_INT(work.tick, 0);
        CHECK_INT(TASK_TIMER(&work), 0);
        if (cruising) {
            CHECK_INT(record->angles[ROBO_PITCH], 0);
            CHECK_INT(record->angles[ROBO_SWAY], 16);
        } else {
            CHECK_INT(record->angles[ROBO_PITCH],
                      0x1a00 + (Angle)(2.5F * ANGLE_PER_DEGREE));
            CHECK_NEAR(record->angles[ROBO_SWAY], 0x4000, 1);
        }
        check_point(&work.pos, 1.0F, 130.0F, 3.0F);
        check_point(&record->home, 1.0F, 130.0F, 3.0F);
        CHECK_INT(record->turn_speed, 0xe0);
        CHECK_INT(record->aim_y, 0x1234);
        CHECK_INT(record->angles[ROBO_HEAD], 0x1234);
        CHECK_FLOAT(LIFT(record), 5.0F);
        CHECK_FLOAT(THRUST(record), 0.1F);
        CHECK_INT(SPIN(record), 0);
        CHECK_PTR(record->action, &robo_action);
        CHECK_PTR(record->next_action, &robo_action);
        CHECK_FLOAT(record->frame, 0.0F);
        check_point(&record->probe_offset, 0.0F, -5.0F, 0.0F);
        CHECK_FLOAT(record->top, 15.0F);
        CHECK_FLOAT(record->radius, 15.0F);
        CHECK_FLOAT(record->bottom, -3.0F);
        CHECK_FLOAT(record->wall_bounce, 1.0F);
        CHECK_FLOAT(record->shadow_size, 1.6F);
        CHECK_FLOAT(record->shadow_ratio, 1.0F);
        CHECK((record->flags & (ENEMY_KEEP_ON_LEDGE | ENEMY_SHADOW)) ==
              (ENEMY_KEEP_ON_LEDGE | ENEMY_SHADOW));
        CHECK_INT(work.flags, ROBO_CARRYING | ROBO_SOLID);
        CHECK_PTR(self.step, robo_step);
        CHECK_PTR(self.draw, robo_draw);
        CHECK_PTR(self.destructor, robo_destroy);
        /* its copy of the grabber's model, with a face of its own */
        CHECK(VARS(&work)->grabber != robo_grabber_model);
        CHECK(VARS(&work)->grabber->mats != grabber_materials);
        CHECK_INT(VARS(&work)->grabber->mats[1].attr_texId, 7);
        CHECK_INT(VARS(&work)->grabber->mats[4].attr_texId, 9);
        CHECK_INT(VARS(&work)->grabber->mats[3].attr_texId, 19);
        CHECK(VARS(&work)->grabber->mats[5].attr_texId != 0x5a5a5a);
        CHECK_INT(made, 1);
        CHECK_PTR(GRABBER->step, grabber_init);
        CHECK_INT(GRAB->submode, 0);
        CHECK_INT(GRAB->timer, 0);
        check_point(&GRAB->pos, 1.0F, 130.0F, 3.0F);
        CHECK_INT(GRAB->ang.y, 0x1234);
        CHECK_FLOAT(GRAB->scl.x, work.scl.x);
        task_step_children(&self);
        CHECK_PTR(GRABBER->step, grabber_step);
        CHECK_PTR(GRABBER->draw, grabber_draw);
        CHECK_INT(GRAB->mode, GRABBER_WAIT);
        CHECK_INT(GRAB->timer, 0);
        CHECK_INT(GRAB->collision->kind, COLLISION_ENEMY);
        CHECK_INT(GRAB->collision->count, 2);
        CHECK_INT(GRAB->flags & GRABBER_UNK_400, GRABBER_UNK_400);
        check_point(&GRAB->pos, 1.0F, 110.0F, 3.0F);
        CHECK_INT(GRAB_RECORD->turn_speed, 0x200);
        CHECK_INT(GRAB_RECORD->aim_y, 0x1234);
        CHECK_INT(GRAB_RECORD->angles[ROBO_HEAD], 0x1234);
        CHECK_FLOAT(GRABBER_THRUST(GRAB_RECORD), 0.05F);
        CHECK_FLOAT(GRAB_RECORD->top, 5.0F);
        CHECK_FLOAT(GRAB_RECORD->radius, 10.0F);
        CHECK_FLOAT(GRAB_RECORD->bottom, 0.0F);
        CHECK_FLOAT(GRAB_RECORD->step_down, 50.0F);
        CHECK_FLOAT(GRAB_RECORD->wall_bounce, 1.0F);
        CHECK_FLOAT(GRAB_RECORD->shadow_size, 1.6F);
        CHECK_FLOAT(GRAB_RECORD->shadow_ratio, 1.0F);
        GRABBER->destructor(GRABBER);
        self.destructor(&self);
        CHECK_INT(frees >= 2, TRUE);
        CHECK(VARS(&work)->grabber == NULL);
    }
}

TEST(a_robo_with_no_room_for_its_grabber)
{
    world_setup();
    data_setup();
    room = 0;
    robo_init(&self);
    CHECK(self.child == NULL);
    CHECK_PTR(self.step, robo_step);
    VARS(&work)->grabber->mats = NULL;
    frees = 0;
    robo_destroy(&self);
    CHECK(VARS(&work)->grabber == NULL);
    frees = 0;
    robo_destroy(&self); /* with none left to free, only its record */
    CHECK(VARS(&work)->grabber == NULL);
}

TEST(a_robo_in_the_editor)
{
    world_setup();
    data_setup();
    placing = TRUE;
    work.flags = ROBO_FETCH | ROBO_SWINGING | ROBO_BLENDING;
    robo_init(&self);
    CHECK(work.collision == NULL);
    CHECK_INT(made, 0);
    CHECK_INT(work.flags, ROBO_CARRYING | ROBO_SOLID);
    CHECK_PTR(self.step, robo_step);
    edit_mode = 1;
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    step();
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &robo_action);
    CHECK_FLOAT(drawn[0].frame, 1.0F);
    CHECK_PTR(drawn[0].texlist, &e_robo_texlist);
    check_point(&drawn[0].at, 1.0F, 2.0F, 3.0F);
    check_point(&drawn[0].x, 0.0F, 0.0F, -1.2F);
    check_point(&drawn[0].y, 0.8485F, 0.8485F, 0.0F); /* leaning */
    CHECK_INT(_stack_size_, DEPTH);
    work.scl.x = -1.0F;
    step();
    check_point(&drawn[0].at, 1.0F, 2.0F, 3.0F);
    check_point(&drawn[0].x, 0.0F, 0.0F, -1.2F);
    check_point(&drawn[0].y, 0.0F, 1.2F, 0.0F);
    CHECK_FLOAT(drawn[0].frame, 1.0F);
    CHECK_INT(registers, 0);
    CHECK_INT(_stack_size_, DEPTH);
    start();
    edit_mode = 1;
    GRAB->mode = GRABBER_CHASE;
    step_grabber();
    CHECK_INT(draws, 0);
    CHECK_INT(TASK_TIMER(GRAB), 0);
}

/* the parts, drawn from at, with the body's axes as given */
static void check_drawn(int at, Float across, Float up)
{
    CHECK_PTR(drawn[at].what, &robo_action);
    CHECK_PTR(drawn[at].texlist, &e_robo_texlist);
    CHECK_FLOAT(drawn[at].material[0], 0.0F);
    check_point(&drawn[at].at, 1.0F, 2.5F, 3.0F);
    check_point(&drawn[at].z, 0.0F, across, 0.0F);
    check_point(&drawn[at].y, -up, 0.0F, 0.0F);
    CHECK_PTR(drawn[at + 1].what, &robo_head_model);
    /* the head, a quarter turn from the body about its up axis */
    check_point(&drawn[at + 1].y, -up, 0.0F, 0.0F);
    check_point(&drawn[at + 1].z, 0.0F, 0.0F, -across);
}

TEST(how_a_robo_draws)
{
    start();
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    place(&work.scl, 0.8F, 1.2F, 1.0F);
    BOB(record) = 0.5F;
    record->frame = 4.0F;
    record->angles[ROBO_PITCH] = 0x4000;
    record->angles[ROBO_HEAD] = 0x4000;
    material[0] = 9.0F;
    draws = 0;
    self.draw(&self);
    CHECK_INT(draws, 3);
    check_drawn(0, 1.2F, 1.8F);
    CHECK_FLOAT(drawn[0].frame, 4.0F);
    CHECK_PTR(drawn[2].what, VARS(&work)->grabber);
    CHECK_FLOAT(view_radius, 10.0F);
    check_point((NJS_POINT3 *)&view_asked, 1.0F, 2.0F, 3.0F);
    CHECK_NEAR(record->matrix[12], 1.0F, 0.0001F);
    CHECK_INT(_stack_size_, DEPTH);
    /* the split frame's second picture keeps the matrix */
    work.pos.x = 7.0F;
    frame_redrawing = TRUE;
    draws = 0;
    self.draw(&self);
    frame_redrawing = FALSE;
    CHECK_INT(draws, 3);
    CHECK_NEAR(drawn[0].at.x, 7.0F, 0.0001F);
    CHECK_NEAR(record->matrix[12], 1.0F, 0.0001F);
    work.pos.x = 1.0F;
    /* the spin turns the body and the grabber, not the head */
    record->angles[ROBO_PITCH] = 0;
    record->angles[ROBO_HEAD] = 0;
    SPIN(record) = 0x4000;
    work.flags &= ~ROBO_CARRYING;
    draws = 0;
    self.draw(&self);
    CHECK_INT(draws, 2);
    check_point(&drawn[0].z, 0.0F, 0.0F, -1.2F);
    check_point(&drawn[1].z, 1.2F, 0.0F, 0.0F);
    /* leaning */
    SPIN(record) = 0;
    work.ang.x = 0x4000;
    draws = 0;
    self.draw(&self);
    check_point(&drawn[0].y, 0.0F, 0.0F, 1.8F);
    work.ang.x = 0;
    work.ang.z = 0x4000;
    draws = 0;
    self.draw(&self);
    check_point(&drawn[0].z, 0.0F, 1.2F, 0.0F);
    work.ang.z = 0;
    work.ang.y = 0x4000;
    record->angles[ROBO_HEAD] = 0x4000;
    draws = 0;
    self.draw(&self);
    check_point(&drawn[0].z, 0.0F, 0.0F, -1.2F);
    check_point(&drawn[1].z, 0.0F, 0.0F, -1.2F);
    /* in a blend */
    work.flags |= ROBO_BLENDING;
    record->blend = 0.25F;
    record->next_frame = 23.0F;
    draws = 0;
    self.draw(&self);
    CHECK_PTR(drawn[0].what, &action_object);
    CHECK_FLOAT(link_ratio, 0.25F);
    CHECK_PTR(linked.motion[0], &action_motion);
    CHECK_PTR(linked.motion[1], &action_motion);
    CHECK_FLOAT(linked.frame[0], 4.0F);
    CHECK_FLOAT(linked.frame[1], 23.0F);
    in_view = FALSE;
    draws = 0;
    self.draw(&self);
    CHECK_INT(draws, 0);
    CHECK_INT(_stack_size_, DEPTH);
}

TEST(how_a_robo_animates)
{
    start();
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    place(&work.scl, 0.8F, 1.2F, 1.0F);
    BOB(record) = 0.5F;
    record->frame = 4.0F;
    record->angles[ROBO_PITCH] = 0x4000;
    record->angles[ROBO_HEAD] = 0x4000;
    material[0] = 9.0F;
    draws = 0;
    robo_animate(&work, record);
    CHECK_INT(draws, 3);
    check_drawn(0, 1.2F, 1.8F);
    CHECK_FLOAT(drawn[0].frame, 4.0F);
    CHECK_PTR(drawn[2].what, VARS(&work)->grabber);
    CHECK_FLOAT(view_radius, 10.0F);
    CHECK_NEAR(record->matrix[12], 1.0F, 0.0001F);
    /* its squash springs back */
    CHECK_NEAR(work.scl.y, 1.136F, 0.0001F);
    CHECK_NEAR(work.scl.x, 0.864F, 0.0001F);
    CHECK_INT(_stack_size_, DEPTH);
    record->angles[ROBO_PITCH] = 0;
    record->angles[ROBO_HEAD] = 0;
    SPIN(record) = 0x4000;
    work.flags &= ~ROBO_CARRYING;
    place(&work.scl, 1.0F, 1.0F, 1.0F);
    record->scale_speed = 0.0F;
    draws = 0;
    robo_animate(&work, record);
    CHECK_INT(draws, 2);
    check_point(&drawn[0].z, 0.0F, 0.0F, -1.5F);
    check_point(&drawn[1].z, 1.5F, 0.0F, 0.0F);
    SPIN(record) = 0;
    work.ang.x = 0x4000;
    draws = 0;
    robo_animate(&work, record);
    check_point(&drawn[0].y, 0.0F, 0.0F, 1.5F);
    work.ang.x = 0;
    work.ang.z = 0x4000;
    draws = 0;
    robo_animate(&work, record);
    check_point(&drawn[0].z, 0.0F, 1.5F, 0.0F);
    work.ang.z = 0;
    work.ang.y = record->angles[ROBO_HEAD] = 0x4000;
    draws = 0;
    robo_animate(&work, record);
    check_point(&drawn[1].z, 0.0F, 0.0F, -1.5F);
    /* a blend goes on out of view, and moves the stage on as it ends */
    in_view = FALSE;
    work.submode = 2;
    work.flags |= ROBO_BLENDING;
    record->blend = 0.8F;
    record->next_frame = 23.0F;
    record->next_action = NULL;
    draws = 0;
    robo_animate(&work, record);
    CHECK_INT(draws, 0);
    CHECK_NEAR(record->blend, 0.9F, 0.0001F);
    CHECK_INT(work.submode, 2);
    in_view = TRUE;
    robo_animate(&work, record);
    CHECK_PTR(drawn[0].what, &action_object);
    CHECK_PTR(linked.motion[0], &action_motion);
    CHECK_PTR(linked.motion[1], &action_motion);
    CHECK_FLOAT(linked.frame[0], 4.0F);
    CHECK_FLOAT(linked.frame[1], 23.0F);
    CHECK_NEAR(link_ratio, 1.0F, 0.0001F);
    check_point(&drawn[0].z, 0.0F, 0.0F, -1.5F);
    record->blend = 0.95F;
    in_view = FALSE;
    robo_animate(&work, record);
    CHECK_FLOAT(record->blend, 0.0F);
    CHECK_FLOAT(record->frame, 23.0F);
    CHECK(record->action == NULL);
    CHECK_INT(work.submode, 3);
}

TEST(how_a_robo_moves)
{
    start();
    place(&record->motion.speed, 1.0F, 2.0F, 3.0F);
    place(&record->motion.accel, 0.1F, 0.2F, 0.3F);
    robo_move(&work, record);
    check_point(&record->motion.speed, 1.06F, 2.06F, 3.18F);
    check_point(&work.pos, 1.06F, 2.06F, 3.18F);
    check_point(&record->motion.accel, 0.0F, 0.0F, 0.0F);
    LIFT(record) = 5.0F;
    work.pos.y = 12.0F;
    record->ground.sides[SIDE_BELOW].level = 7.0F;
    record->motion.accel.y = 1.0F;
    robo_lift(&work, record);
    CHECK_NEAR(record->motion.accel.y, 1.5F, 0.0001F);
}

TEST(what_a_robo_notices)
{
    start();
    place(&players[0].pos, 0.0F, 0.0F, 149.9F);
    CHECK_INT(robo_notices(&work, record), FALSE);
    jumped = TRUE;
    CHECK_INT(robo_notices(&work, record), TRUE);
    players[0].pos.z = 150.0F;
    CHECK_INT(robo_notices(&work, record), FALSE);
    players[0].pos.z = 149.9F;
    jumped = FALSE;
    player_zero.consts.trot_speed = 2.0F;
    player_zero.speed.x = 2.0F * 1.8F;
    CHECK_INT(robo_notices(&work, record), TRUE);
    player_zero.speed.x = 3.59F;
    CHECK_INT(robo_notices(&work, record), FALSE);
}

TEST(what_a_robo_sees)
{
    start();
    /* past its notice, along z, which a heading of 0xc000 faces */
    place(&players[0].pos, 0.0F, 0.0F, 199.0F);
    record->angles[ROBO_HEAD] = 0xc000 + 2729;
    work.tick = 100;
    CHECK_INT(robo_search(&work, record), TRUE);
    record->angles[ROBO_HEAD] = 0xc000 - 2729;
    CHECK_INT(robo_search(&work, record), TRUE);
    record->angles[ROBO_HEAD] = 0xc000 + 2731;
    CHECK_INT(robo_search(&work, record), FALSE);
    record->angles[ROBO_HEAD] = 0xc000 + SIGHT_ANGLE;
    CHECK_INT(robo_search(&work, record), FALSE);
    record->angles[ROBO_HEAD] = 0xc000;
    players[0].pos.z = 200.0F;
    CHECK_INT(robo_search(&work, record), FALSE);
    place(&players[0].pos, 0.0F, 39.9F, 190.0F);
    CHECK_INT(robo_search(&work, record), TRUE);
    players[0].pos.y = 40.0F;
    CHECK_INT(robo_search(&work, record), FALSE);
    players[0].pos.y = -39.9F;
    CHECK_INT(robo_search(&work, record), TRUE);
    players[0].pos.y = -40.0F;
    CHECK_INT(robo_search(&work, record), FALSE);
    place(&work.pos, 100.0F, 100.0F, 100.0F);
    place(&players[0].pos, 150.0F, 100.0F, 100.0F);
    record->angles[ROBO_HEAD] = 0;
    CHECK_INT(robo_search(&work, record), TRUE);
    players[0].pos.z = 150.0F;
    record->angles[ROBO_HEAD] = -0x2000;
    CHECK_INT(robo_search(&work, record), TRUE);
}

TEST(how_a_robo_wanders)
{
    start();
    random_count = 2;
    randoms[0] = UNIT / 2;
    randoms[1] = UNIT / 4;
    record->aim_y = 0x100;
    work.tick = 100;
    TASK_TIMER(&work) = 100;
    CHECK_INT(robo_search(&work, record), FALSE);
    CHECK_INT(TASK_TIMER(&work), 100);
    CHECK_INT(record->aim_y, 0x100);
    TASK_TIMER(&work) = 101;
    robo_search(&work, record);
    CHECK_INT(TASK_TIMER(&work), 0);
    CHECK_INT(work.tick, 95);
    CHECK_NEAR(record->aim_y, 0x4000, 1);
    /* a long wander turns all along */
    randoms[0] = randoms[1] = UNIT - 1;
    TASK_TIMER(&work) = 96;
    record->aim_y = 0x100;
    robo_search(&work, record);
    CHECK_INT(work.tick, 129);
    CHECK_INT(record->aim_y, 0x300);
    robo_search(&work, record);
    CHECK_INT(record->aim_y, 0x500);
    /* 120 does neither */
    randoms[0] = UNIT * 6 / 7 + 1;
    random_next = 0;
    TASK_TIMER(&work) = 130;
    robo_search(&work, record);
    CHECK_INT(work.tick, 120);
    CHECK_INT(record->aim_y, 0x500);
    work.tick = 121;
    robo_search(&work, record);
    CHECK_INT(record->aim_y, 0x700);
    /* a player it notices but doesn't see draws it */
    place(&players[0].pos, 0.0F, 50.0F, -100.0F);
    jumped = TRUE;
    TASK_TIMER(&work) = 9;
    CHECK_INT(robo_search(&work, record), FALSE);
    CHECK_INT(TASK_TIMER(&work), 0);
    CHECK_INT(work.tick, 90);
    CHECK_NEAR((Uint16)record->aim_y, 0x4000, 1);
}

TEST(a_robo_hovers)
{
    enter(ROBO_HOVER);
    record->angles[ROBO_SWAY] = 0x4000;
    record->angles[ROBO_BOB] = 0x4000;
    record->angles[ROBO_HEAD] = 0x1000;
    TASK_TIMER(&work) = 9;
    step();
    CHECK_INT(work.mode, ROBO_HOVER);
    CHECK_NEAR(record->angles[ROBO_PITCH], 1456 - 0x1a00, 1);
    CHECK_FLOAT(record->frame, 1.0F);
    CHECK_INT(record->angles[ROBO_SWAY], 0x4180);
    CHECK_FLOAT(BOB(record), 0.5F);
    CHECK_INT(record->angles[ROBO_BOB], 0x4130);
    CHECK_FLOAT(LIFT(record), 1.9F);
    CHECK_INT(record->angles[ROBO_HEAD], 0xf80);
    CHECK_NEAR(work.pos.y, -0.06F, 0.0001F);
    CHECK_INT(draws, 4);
    CHECK_PTR(drawn[0].what, shadow_object);
    CHECK_INT(TASK_TIMER(&work), 10);
    CHECK_INT(registers, 1);
    CHECK_INT(sounds, 1);
    CHECK_INT(sound_last, SE_HOVER);
    CHECK_INT(sound_id, (int)(size_t)(void *)&work);
    CHECK_NEAR(sound_at.y, work.pos.y, 0.0001F);
    CHECK_NEAR(record->last_pos.y, work.pos.y, 0.0001F);
    CHECK_FLOAT(leave_range, 490000.0F);
    jumped = TRUE;
    place(&players[0].pos, 0.0F, 0.0F, 100.0F);
    step();
    CHECK_INT(work.mode, ROBO_RISE);
    CHECK_INT(record->last_mode, ROBO_HOVER);
    CHECK_INT(TASK_TIMER(&work), 1);
    work.flags &= ~ROBO_SOLID;
    step();
    CHECK_INT(registers, 0);
    leaving = TRUE;
    step();
    CHECK_INT(draws, 0);
}

TEST(a_robo_leans_back_to_its_hover)
{
    enter(ROBO_HOVER);
    work.flags |= ROBO_LEANING;
    record->angles[ROBO_PITCH] = 0;
    record->angles[ROBO_SWAY] = 0;
    record->frame = 5.0F;
    step();
    CHECK_INT(record->angles[ROBO_PITCH], -0x44);
    CHECK_NEAR(record->frame, 4.88F, 0.0001F);
    CHECK_INT(work.flags & ROBO_LEANING, ROBO_LEANING);
    CHECK_INT(record->angles[ROBO_SWAY], 0x180);
    record->angles[ROBO_PITCH] = HOVER_PITCH + 0x44;
    record->frame = 0.6F;
    step();
    CHECK_INT(record->angles[ROBO_PITCH], HOVER_PITCH);
    CHECK_INT(work.flags & ROBO_LEANING, ROBO_LEANING);
    CHECK_FLOAT(record->frame, 0.5F);
    step();
    CHECK_INT(record->angles[ROBO_PITCH], HOVER_PITCH);
    CHECK_INT(work.flags & ROBO_LEANING, 0);
    CHECK_INT(record->angles[ROBO_SWAY], 0x8180);
}

TEST(a_robo_rises)
{
    int i;

    enter(ROBO_RISE);
    record->angles[ROBO_PITCH] = 0x1000;
    record->angles[ROBO_BOB] = 0x4000 - 0x190;
    record->frame = 8.9F;
    LIFT(record) = 2.0F;
    for (i = 0; work.mode == ROBO_RISE; i++) {
        CHECK(i < 99);
        step();
        /* it puffs from its sides in two spells of ten */
        CHECK_INT(puff_count, i < 10 || (i >= 17 && i < 27) ? 3 : 1);
        CHECK_PTR(puff_kinds[puff_count - 1], &robo_below_puff);
        CHECK_INT(sound_last, SE_RISE);
        if (i == 0) {
            CHECK_PTR(puff_kinds[0], &robo_side_puff);
            CHECK_INT(record->angles[ROBO_PITCH], 0xf50);
            CHECK_FLOAT(BOB(record), 0.5F);
            CHECK_NEAR(record->frame, 9.12F, 0.0001F);
            CHECK_NEAR(LIFT(record), 2.05F, 0.0001F);
            CHECK_INT(draws, 4);
        }
    }
    CHECK_INT(i, 42);
    CHECK_NEAR(record->frame, 9.12F, 0.0001F);
    CHECK_NEAR(LIFT(record), 2.1F, 0.051F);
    CHECK_INT(work.mode, ROBO_CRUISE);
    CHECK_INT(record->last_mode, ROBO_RISE);
    CHECK_INT(TASK_TIMER(&work), 1);
    CHECK_INT(record->angles[ROBO_BEAT], 0x4000);
    CHECK_INT(record->angles[ROBO_HEAD_SPEED], 0x1a0);
    CHECK_INT(record->angles[ROBO_TURN_SPEED], 0x70);
}

TEST(a_robo_cruises)
{
    enter(ROBO_CRUISE);
    record->angles[ROBO_BEAT] = 0x4000 - 0x300;
    record->angles[ROBO_BOB] = 0x4000 - 0x1b0;
    record->angles[ROBO_HEAD_SPEED] = 0x1a0;
    record->angles[ROBO_TURN_SPEED] = 0x70;
    record->aim_y = 0x3000;
    work.tick = 99;
    THRUST(record) = 1.0F;
    step();
    CHECK_INT(work.mode, ROBO_CRUISE);
    CHECK_NEAR(work.pos.x, 0.02F, 0.0001F);
    CHECK_INT(record->angles[ROBO_HEAD], 0x1a0);
    CHECK_INT(work.ang.y, 0x70);
    CHECK_FLOAT(record->frame, 9.0F);
    CHECK_FLOAT(BOB(record), 0.5F);
    CHECK_INT(draws, 4);
    CHECK_INT(registers, 1);
    CHECK_INT(work.flags & ROBO_CARRYING, ROBO_CARRYING);
    work.ang.y = 0x4000;
    record->motion.speed.x = record->motion.speed.z = 0.0F;
    place(&work.pos, 0.0F, 0.0F, 0.0F);
    record->angles[ROBO_HEAD] = 0;
    place(&players[0].pos, 100.0F, 0.0F, 0.0F);
    step();
    CHECK_NEAR(work.pos.z, -0.02F, 0.0001F);
    CHECK_INT(work.mode, ROBO_WATCH);
    CHECK_INT(record->last_mode, ROBO_CRUISE);
    CHECK_INT(TASK_TIMER(&work), 1);
    CHECK_INT(work.flags & ROBO_CARRYING, 0);
    CHECK_INT(record->angles[ROBO_HEAD_SPEED], 0x1a0);
    CHECK_INT(record->angles[ROBO_TURN_SPEED], 0xb0);
    /* and lets its grabber go as it does */
    CHECK_INT(GRAB->mode, GRABBER_RISE);
}

TEST(a_robo_watches)
{
    enter(ROBO_WATCH);
    GRAB->mode = GRABBER_IDLE;
    place(&players[0].pos, 0.0F, 0.0F, -100.0F);
    record->angles[ROBO_BEAT] = 0x4000 - 0x220;
    record->angles[ROBO_BOB] = 0x4000 - 0x1b0;
    record->angles[ROBO_HEAD_SPEED] = 0x1a0;
    record->angles[ROBO_TURN_SPEED] = 0xb0;
    step();
    CHECK_INT(work.mode, ROBO_WATCH);
    CHECK_NEAR((Uint16)record->aim_y, 0x4000, 1);
    CHECK_INT(record->angles[ROBO_HEAD], 0x1a0);
    CHECK_INT(work.ang.y, 0xb0);
    CHECK_FLOAT(record->frame, 9.0F);
    CHECK_FLOAT(BOB(record), 0.5F);
    CHECK_INT(draws, 4);
    /* it goes for a grabber that calls, but not in a swing */
    own_shapes[1].flags &= ~SHAPE_OFF;
    place(&GRAB->pos, 5.0F, 6.0F, 7.0F);
    work.flags |= ROBO_FETCH | ROBO_SWINGING;
    step();
    CHECK_INT(work.mode, ROBO_WATCH);
    work.flags &= ~ROBO_SWINGING;
    step();
    CHECK_INT(work.mode, ROBO_AIM);
    CHECK_INT(record->last_mode, ROBO_WATCH);
    CHECK_INT(TASK_TIMER(&work), 1);
    check_point(&record->target, 5.0F, 6.0F, 7.0F);
    CHECK_INT(record->angles[ROBO_HEAD_SPEED], 0x500);
    CHECK_INT(record->angles[ROBO_TURN_SPEED], 0x3b0);
    CHECK_INT(own_shapes[1].flags & SHAPE_OFF, SHAPE_OFF);
    /* with no grabber it has no target */
    work.mode = ROBO_WATCH;
    self.child = NULL;
    place(&record->target, 1.0F, 1.0F, 1.0F);
    step();
    CHECK_INT(work.mode, ROBO_AIM);
    check_point(&record->target, 1.0F, 1.0F, 1.0F);
}

TEST(a_robo_swings)
{
    int up, out, down;

    enter(ROBO_WATCH);
    GRAB->mode = GRABBER_IDLE;
    place(&players[0].pos, 0.0F, 0.0F, -60.0F);
    work.pos.y = 0.0F;
    step();
    CHECK_INT(work.mode, ROBO_WATCH);
    place(&work.pos, 0.0F, 0.0F, 0.0F);
    players[0].pos.z = -59.9F;
    step();
    CHECK_INT(work.mode, ROBO_SWING);
    CHECK_INT(record->last_mode, ROBO_WATCH);
    CHECK_INT(work.submode, SWING_SPIN_UP);
    CHECK_INT(work.flags & (ROBO_SWINGING | ROBO_BLENDING),
              ROBO_SWINGING | ROBO_BLENDING);
    CHECK_FLOAT(record->next_frame, 23.0F);
    CHECK_INT(TASK_TIMER(&work), 1);
    SWING_FROM(record) = 7.5F;
    record->blend = 0.0F;
    work.ang.y = 0;
    for (up = 0; work.submode == SWING_SPIN_UP; up++) {
        CHECK(up < 99);
        CHECK_INT(SPIN(record), up * 0x800);
        CHECK_INT(own_shapes[1].flags & SHAPE_OFF, SHAPE_OFF);
        step();
        if (up == 0) {
            CHECK_INT(work.ang.y, 0x900);
            CHECK_INT(draws, 4);
            CHECK_PTR(drawn[1].what, &action_object);
        }
    }
    CHECK_INT(up, 10);
    CHECK_FLOAT(record->frame, 23.0F);
    CHECK_INT(work.submode, SWING_OUT);
    for (out = 0; work.submode == SWING_OUT; out++) {
        CHECK(out < 99);
        CHECK_NEAR(record->frame, 23.0F + (0.45F * out), 0.001F);
        step();
        CHECK_INT(own_shapes[1].flags & SHAPE_OFF, 0);
        CHECK_INT(work.flags & ROBO_BLENDING, 0);
    }
    CHECK_INT(out, 14);
    CHECK_FLOAT(record->frame, 29.0F);
    CHECK_FLOAT(record->next_frame, 7.5F);
    CHECK_INT(SPIN(record), up * 0x800);
    TASK_TIMER(&work) = 20;
    own_shapes[1].flags |= SHAPE_OFF;
    step();
    CHECK_INT(own_shapes[1].flags & SHAPE_OFF, 0);
    CHECK_INT(work.submode, SWING_HOLD);
    step();
    CHECK_INT(work.submode, SWING_SPIN_DOWN);
    for (down = 0; work.submode == SWING_SPIN_DOWN; down++) {
        CHECK(down < 99);
        step();
        CHECK_INT(own_shapes[1].flags & SHAPE_OFF, SHAPE_OFF);
        CHECK_INT(work.flags & ROBO_BLENDING, ROBO_BLENDING);
    }
    CHECK_INT(down, up);
    CHECK_INT(SPIN(record), 0);
    CHECK_FLOAT(record->frame, 7.5F);
    CHECK_INT(work.submode, SWING_DONE);
    step();
    CHECK_INT(work.mode, ROBO_WATCH);
    CHECK_INT(TASK_TIMER(&work), 1);
    CHECK_INT(work.flags & (ROBO_SWINGING | ROBO_BLENDING), 0);
}

TEST(the_arms_knock_the_player_away)
{
    enter(ROBO_SWING);
    place(&work.pos, 100.0F, 0.0F, 50.0F);
    place(&players[0].pos, 110.0F, 5.0F, 60.0F);
    hit_by(COLLISION_PLAYER);
    work.flags &= ~COLLISION_DAMAGED;
    collision.own_shape = 1;
    robo_swing(&work, record);
    CHECK_INT(sends, 0);
    collision.flags |= COLLISION_HIT;
    robo_swing(&work, record);
    CHECK_INT(sends, 1);
    check_point(&sent, 3.5F, 1.8F, 0.0F);
    CHECK_INT(sent_ang[0], 0);
    CHECK_NEAR(sent_ang[1], 0x2000, 20);
    CHECK_INT(sent_ang[2], 0);
    CHECK_INT(sent_steps, 60);
    CHECK_FLOAT(players[0].pos.y, 6.0F);
    collision.own_shape = 0;
    robo_swing(&work, record);
    CHECK_INT(sends, 1);
    collision.own_shape = 1;
    touching.kind = COLLISION_OBJECT;
    robo_swing(&work, record);
    CHECK_INT(sends, 1);
}

TEST(a_robo_aims)
{
    int i;

    enter(ROBO_AIM);
    place(&record->target, 0.0F, 0.0F, -100.0F);
    SPIN(record) = 0x300;
    record->angles[ROBO_BOB] = 0x800;
    record->frame = 14.95F;
    LIFT(record) = 1.52F;
    step();
    CHECK_INT(record->angles[ROBO_HEAD], 0x1a0);
    CHECK_INT(work.ang.y, 0xb0);
    CHECK_INT(SPIN(record), 0x200);
    CHECK_INT((Sint16)record->angles[ROBO_PITCH],
              (Sint16)(record->angles[ROBO_PITCH]));
    CHECK_FLOAT(BOB(record), 0.5F);
    CHECK_NEAR(record->frame, 15.04F, 0.0001F);
    CHECK_NEAR(LIFT(record), 1.48F, 0.0001F);
    CHECK_INT(draws, 4);
    record->angles[ROBO_PITCH] = 0;
    step();
    CHECK_INT(record->angles[ROBO_PITCH], -0x100);
    CHECK_NEAR(record->frame, 15.04F, 0.0001F);
    CHECK_NEAR(LIFT(record), 1.48F, 0.0001F);
    record->angles[ROBO_PITCH] = -0x2700;
    step();
    CHECK_INT(record->angles[ROBO_PITCH], -0x2800);
    step();
    CHECK_INT((Uint16)record->angles[ROBO_PITCH], 0xd800);
    step();
    CHECK_INT((Uint16)record->angles[ROBO_PITCH], 0xd800);
    for (i = 5; work.mode == ROBO_AIM; i++) {
        CHECK(i < 99);
        step();
    }
    CHECK_INT(i, 62);
    CHECK_INT(work.mode, ROBO_SWOOP);
    CHECK_INT(record->last_mode, ROBO_AIM);
    CHECK_INT(TASK_TIMER(&work), 1);
    CHECK_INT(record->angles[ROBO_HEAD_SPEED], 0x300);
    CHECK_INT(record->angles[ROBO_TURN_SPEED], 0x1d0);
}

TEST(a_robo_swoops)
{
    enter(ROBO_SWOOP);
    GRAB->mode = GRABBER_IDLE;
    place(&GRAB->pos, 0.0F, 9.0F, -100.0F);
    THRUST(record) = 1.0F;
    record->angles[ROBO_BOB] = 0x800;
    record->angles[ROBO_HEAD_SPEED] = 0x300;
    record->angles[ROBO_TURN_SPEED] = 0x1d0;
    step();
    check_point(&record->target, 0.0F, 9.0F, -100.0F);
    CHECK_NEAR(work.pos.x, 1.0F, 0.0001F);
    CHECK_INT(record->angles[ROBO_HEAD], 0x300);
    CHECK_INT(work.ang.y, 0x1d0);
    CHECK_FLOAT(BOB(record), 0.5F);
    CHECK_INT(draws, 4);
    CHECK_INT(puff_count, 5);
    CHECK_PTR(puff_kinds[0], &robo_below_puff);
    CHECK_PTR(puff_kinds[1], &robo_ground_puff);
    CHECK_INT(trails, 1);
    CHECK_INT(sound_last, SE_SWOOP);
    CHECK_INT(work.mode, ROBO_SWOOP);
    place(&record->motion.speed, 0.0F, 0.0F, 0.0F);
    place(&work.pos, 0.0F, 0.0F, 0.0F);
    work.ang.y = 0x4000;
    record->angles[ROBO_HEAD] = 0x4000;
    step();
    CHECK_NEAR(work.pos.z, -1.0F, 0.0001F);
    THRUST(record) = 0.0F;
    place(&record->motion.speed, 0.0F, 0.0F, 0.0F);
    place(&work.pos, 0.0F, 0.0F, 0.0F);
    place(&GRAB->pos, 0.0F, 900.0F, -18.0F);
    step();
    CHECK_INT(work.mode, ROBO_SWOOP);
    self.child = NULL;
    place(&record->target, 12.0F, 900.0F, 13.0F);
    step();
    CHECK_INT(work.mode, ROBO_BRAKE);
    CHECK_INT(record->last_mode, ROBO_SWOOP);
    CHECK_INT(TASK_TIMER(&work), 1);
    CHECK_INT(record->angles[ROBO_HEAD_SPEED], 0x1a0);
    CHECK_INT(record->angles[ROBO_TURN_SPEED], 0xa0);
}

TEST(a_robo_brakes)
{
    int i;

    enter(ROBO_BRAKE);
    record->angles[ROBO_PITCH] = 0x1800;
    record->angles[ROBO_BOB] = 0x4000 - 0x500;
    record->angles[ROBO_HEAD_SPEED] = 0x1a0;
    record->angles[ROBO_TURN_SPEED] = 0xa0;
    record->aim_y = 0x4000;
    record->frame = 8.05F;
    LIFT(record) = 1.99F;
    record->motion.speed.x = 1.0F;
    record->motion.speed.z = -1.0F;
    step();
    CHECK_INT(record->angles[ROBO_PITCH], 0x1c00);
    CHECK_FLOAT(BOB(record), 0.5F);
    CHECK_NEAR(record->frame, 7.95F, 0.0001F);
    CHECK_NEAR(LIFT(record), 2.01F, 0.0001F);
    CHECK_INT(record->angles[ROBO_HEAD], 0x1a0);
    CHECK_INT(work.ang.y, 0xa0);
    CHECK_INT(draws, 4);
    CHECK_INT(puff_count, 0);
    CHECK_NEAR(record->motion.speed.x, 0.96F, 0.0001F);
    step();
    CHECK_INT(record->angles[ROBO_PITCH], 0x2000);
    CHECK_NEAR(record->frame, 7.95F, 0.0001F);
    CHECK_NEAR(LIFT(record), 2.01F, 0.0001F);
    step();
    CHECK_INT(record->angles[ROBO_PITCH], 0x2000);
    for (i = 3; work.mode == ROBO_BRAKE; i++) {
        CHECK(i < 99);
        step();
        CHECK_INT(puff_count, i > 10 ? 2 : 0);
        if (i == 11) {
            CHECK_PTR(puff_kinds[0], &robo_brake_puff);
            CHECK_NEAR(record->motion.accel.x, record->motion.speed.x * -0.025F,
                       0.00001F);
            CHECK_NEAR(record->motion.accel.z, record->motion.speed.z * -0.025F,
                       0.00001F);
        }
    }
    CHECK_INT(i, 42);
    CHECK_INT(work.mode, ROBO_CLIMB);
    CHECK_INT(record->last_mode, ROBO_BRAKE);
    CHECK_INT(TASK_TIMER(&work), 1);
    CHECK_INT(record->angles[ROBO_BEAT], 0);
    CHECK_INT(record->aim_y, 0x4000 + 0x8000);
}

TEST(a_robo_climbs)
{
    int way;

    enter(ROBO_CLIMB);
    GRAB->mode = GRABBER_IDLE;
    work.flags &= ~ROBO_CARRYING;
    work.flags |= ROBO_FETCH;
    record->angles[ROBO_PITCH] = 0x100;
    record->angles[ROBO_BOB] = 0x4000 - 0x400;
    record->angles[ROBO_BEAT] = 0x4000 - 0x300;
    record->angles[ROBO_HEAD_SPEED] = 0x1a0;
    record->angles[ROBO_TURN_SPEED] = 0xa0;
    record->aim_y = 0x4000;
    step();
    CHECK_INT(work.mode, ROBO_CLIMB);
    CHECK_INT(record->angles[ROBO_PITCH], 0x50);
    CHECK_FLOAT(BOB(record), 0.5F);
    CHECK_FLOAT(record->frame, 9.0F);
    CHECK_INT(record->angles[ROBO_HEAD], 0x1a0);
    CHECK_INT(work.ang.y, 0xa0);
    CHECK_INT(draws, 3);
    step();
    CHECK_INT(record->angles[ROBO_PITCH], 0);
    /* with its grabber back: it sees the player, or tosses a coin */
    for (way = 0; way < 3; way++) {
        work.mode = ROBO_CLIMB;
        TASK_TIMER(&work) = 9;
        work.flags |= ROBO_CARRYING | ROBO_FETCH;
        work.flags &= ~ROBO_LEANING;
        work.tick = 100;
        record->angles[ROBO_HEAD] = record->aim_y = 0;
        random_count = 1;
        randoms[0] = way == 2 ? UNIT / 2 : UNIT / 2 + 1;
        players[0].pos.x = way == 0 ? 100.0F : FAR_OFF;
        step();
        CHECK_INT(work.mode, way == 1 ? ROBO_HOVER : ROBO_CRUISE);
        CHECK_INT(work.flags & ROBO_LEANING, way == 1 ? ROBO_LEANING : 0);
        CHECK_INT(work.flags & ROBO_FETCH, 0);
        CHECK_INT(record->last_mode, ROBO_CLIMB);
        CHECK_INT(TASK_TIMER(&work), 1);
    }
}

TEST(a_robo_falls)
{
    enter(ROBO_FALL);
    step();
    CHECK_INT(work.mode, ROBO_BEATEN);
    CHECK_NEAR(work.pos.y, -0.06F, 0.0001F);
    CHECK_INT(draws, 4);
}

TEST(a_robo_is_beaten)
{
    enter(ROBO_HOVER);
    hit_by(COLLISION_PLAYER);
    collision.flags |= COLLISION_HIT;
    robo_take_hit(&work, record);
    CHECK_INT(work.mode, ROBO_BEATEN);
    CHECK_INT(work.vars.b[1], 0);
    CHECK_INT(work.vars.b[2], 1);
    CHECK_FLOAT(work.scl.z, 0.35F);
    enter(ROBO_HOVER);
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    hit_by(COLLISION_PLAYER);
    collision.flags |= COLLISION_HIT;
    self.work->collision->owner = &self;
    step();
#ifdef SA_US
    /* it takes a step to blow up */
    CHECK_INT(work.mode, ROBO_BEATEN);
    CHECK_INT(explosions, 0);
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    frees = 0;
    step();
#endif
    CHECK_INT(explosions, 1);
    check_point(&explosion_at, 1.0F, 7.0F, 3.0F);
    CHECK_FLOAT(explosion_scale, 1.4F);
    CHECK_INT(animals, 1);
    CHECK_INT(animal_kind, 8);
    check_point(&animal_at, 1.0F, 17.0F, 3.0F);
    CHECK_INT(made, 1 + DEBRIS_COUNT);
    CHECK_INT(kills, 1);
    CHECK(VARS(&work)->grabber == NULL);
    CHECK(frees >= 2);
    CHECK_INT(registers, 0);
    /* its copy with no materials to free */
    enter(ROBO_BEATEN);
    VARS(&work)->grabber->mats = NULL;
    step();
    CHECK(VARS(&work)->grabber == NULL);
}

TEST(a_robo_not_hit)
{
    enter(ROBO_HOVER);
    hit_by(COLLISION_PLAYER);
    work.flags &= ~COLLISION_DAMAGED;
    collision.flags |= COLLISION_HIT;
    robo_take_hit(&work, record);
    CHECK_INT(work.mode, ROBO_HOVER);
#ifndef SA_US
    work.flags |= COLLISION_DAMAGED;
    collision.flags &= ~COLLISION_HIT;
    robo_take_hit(&work, record);
    CHECK_INT(work.mode, ROBO_HOVER);
#endif
}

/* record->matrix at (1, 2, 3), with x turned to -z and z to x */
static void turned_matrix(struct lockon_target *of)
{
    njPushMatrix(NULL);
    njUnitMatrix(NULL);
    njTranslate(NULL, 1.0F, 2.0F, 3.0F);
    njRotateY(NULL, 0x4000);
    njGetMatrix(&of->matrix);
    njPopMatrix(1);
}

TEST(where_a_robos_puffs_go)
{
    start();
    turned_matrix(record);
    puff_count = 0;
    robo_puff_sides(&work, record);
    CHECK_INT(puff_count, 2);
    check_point(&puffs[0].pos, 3.0F, -1.7F, 7.1F);
    check_point(&puffs[1].pos, 3.0F, -1.7F, -1.1F);
    check_point(&puffs[0].speed, 0.6F, -0.8F, 0.0F);
    check_point(&puffs[1].speed, 0.6F, -0.8F, 0.0F);
    CHECK_FLOAT(puffs[0].scale, 0.4F);
    puff_count = 0;
    robo_puff_brake(&work, record);
    CHECK_INT(puff_count, 2);
    check_point(&puffs[0].pos, 2.7F, -1.9F, 7.1F);
    check_point(&puffs[1].pos, 2.7F, -1.9F, -1.1F);
    check_point(&puffs[0].speed, 2.4F, -2.4F, 0.0F);
    check_point(&puffs[1].speed, 2.4F, -2.4F, 0.0F);
    CHECK_FLOAT(puffs[0].scale, 0.8F);
    puff_count = 0;
    robo_puff_below(&work, record);
    CHECK_INT(puff_count, 1);
    check_point(&puffs[0].pos, 1.0F, -2.3F, 3.0F);
    check_point(&puffs[0].speed, 0.0F, -0.7F, 0.0F);
    CHECK_FLOAT(puffs[0].scale, 0.9F);
    trails = 0;
    place(&record->motion.speed, 0.5F, 0.25F, 0.75F);
    robo_trail(&work, record);
    CHECK_INT(trails, 1);
    check_point(&trail.pos, 1.0F, -2.3F, 3.0F);
    check_point(&trail.speed, 0.5F, -1.75F, 0.75F);
    puff_count = 0;
    place(&work.pos, 10.0F, 20.0F, 30.0F);
    record->ground.sides[SIDE_BELOW].level = 5.0F;
    random_count = 1;
    randoms[0] = UNIT / 4;
    robo_puff_ground(&work, record);
    CHECK_INT(puff_count, 4);
    check_point(&puffs[0].pos, 10.0F, 6.0F, 28.0F);
    check_point(&puffs[0].speed, 0.0F, 0.1F, -0.7F);
    check_point(&puffs[1].pos, 8.0F, 6.0F, 30.0F);
    check_point(&puffs[2].pos, 10.0F, 6.0F, 32.0F);
    check_point(&puffs[3].pos, 12.0F, 6.0F, 30.0F);
    CHECK_INT(_stack_size_, DEPTH);
}

TEST(where_a_grabbers_puffs_go)
{
    start();
    turned_matrix(GRAB_RECORD);
    place(&grabber_spray_puff.pos, 9.0F, 9.0F, 9.0F);
    puff_count = 0;
    grabber_spray(GRAB, GRAB_RECORD);
    CHECK_INT(puff_count, 8);
    /* each takes the place of the one before */
    check_point(&puffs[0].pos, 9.0F, 9.0F, 9.0F);
    check_point(&puffs[1].pos, 1.0F, 3.5F, -2.0F);
    check_point(&puffs[1].speed, 0.0F, -0.05F, -0.7F);
    check_point(&puffs[3].pos, -4.0F, 3.5F, 3.0F);
    check_point(&puffs[3].speed, -0.7F, -0.05F, 0.0F);
    check_point(&puffs[2].pos, 1.0F - 3.5355F, 3.5F, 3.0F - 3.5355F);
    check_point(&grabber_spray_puff.pos, 1.0F + 3.5355F, 3.5F, 3.0F - 3.5355F);
    puff_count = 0;
    grabber_drip(GRAB, GRAB_RECORD);
    CHECK_INT(puff_count, 1);
    CHECK_PTR(puff_kinds[0], &grabber_drip_puff);
    check_point(&puffs[0].pos, 1.0F, 3.0F, 3.0F);
    check_point(&puffs[0].speed, 0.0F, -0.5F, 0.0F);
    CHECK_INT(_stack_size_, DEPTH);
}

TEST(how_a_grabber_draws)
{
    start();
    place(&GRAB->pos, 1.0F, 2.0F, 3.0F);
    GRAB->ang.y = 0x4000;
    material[0] = 9.0F;
    GRABBER->draw(GRABBER);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, robo_grabber_model);
    CHECK_PTR(drawn[0].texlist, &e_robo_texlist);
    CHECK_FLOAT(drawn[0].material[0], 0.0F);
    check_point(&drawn[0].at, 1.0F, 2.0F, 3.0F);
    check_point(&drawn[0].z, 0.0F, 0.0F, -1.5F);
    check_point(&drawn[0].y, 0.0F, 1.5F, 0.0F);
    CHECK_FLOAT(view_radius, 20.0F);
    CHECK_NEAR(GRAB_RECORD->matrix[12], 1.0F, 0.0001F);
    frame_redrawing = TRUE;
    GRAB->pos.x = 7.0F;
    GRABBER->draw(GRABBER);
    frame_redrawing = FALSE;
    CHECK_NEAR(drawn[1].at.x, 7.0F, 0.0001F);
    CHECK_NEAR(GRAB_RECORD->matrix[12], 1.0F, 0.0001F);
    in_view = FALSE;
    GRABBER->draw(GRABBER);
    CHECK_INT(draws, 2);
    CHECK_INT(_stack_size_, DEPTH);
}

static void enter_grabber(int mode)
{
    start();
    GRAB->mode = (Sint8)mode;
}

TEST(a_grabber_waits)
{
    enter_grabber(GRABBER_WAIT);
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    record->angles[ROBO_HEAD] = 0x1234;
    step_grabber();
    CHECK_INT(GRAB->mode, GRABBER_WAIT);
    CHECK_INT(TASK_TIMER(GRAB), 1);
    CHECK_INT(draws, 0);
    work.mode = ROBO_WATCH;
    step_grabber();
    CHECK_INT(GRAB->mode, GRABBER_RISE);
    CHECK_INT(GRAB_RECORD->last_mode, GRABBER_WAIT);
    CHECK_INT(TASK_TIMER(GRAB), 1);
    check_point(&GRAB->pos, 1.0F, 2.0F, 3.0F);
    CHECK_INT(GRAB->ang.y, 0x1234);
    GRAB->mode = GRABBER_IDLE;
    step_grabber();
    CHECK_INT(TASK_TIMER(GRAB), 1);
}

TEST(a_grabber_rises)
{
    int i;

    enter_grabber(GRABBER_RISE);
    sides[SIDE_BELOW].level = -31.0F;
    GRAB_RECORD->ground.sides[SIDE_BELOW].level = -31.0F;
    for (i = 0; i < 20; i++) {
        step_grabber();
        CHECK_INT(puff_count, 8);
        CHECK_INT(draws, 2);
    }
    CHECK_NEAR(GRAB->pos.y, 1.0F, 0.001F);
    /* it is high enough */
    GRAB->collision->flags |= COLLISION_HIT;
    GRAB->pos.y = -1.1F;
    step_grabber();
    CHECK_NEAR(GRAB->pos.y, -0.98F, 0.0001F);
    CHECK_INT(puff_count, 1);
    CHECK_PTR(puff_kinds[0], &grabber_drip_puff);
    CHECK_INT(GRAB->mode, GRABBER_RISE);
    step_grabber();
    CHECK_INT(puff_count, 0);
    CHECK_INT(GRAB->mode, GRABBER_CHASE);
    CHECK_INT(GRAB_RECORD->last_mode, GRABBER_RISE);
    CHECK_INT(TASK_TIMER(GRAB), 1);
    CHECK_NEAR(RISEN(GRAB_RECORD), -0.98F, 0.0001F);
    CHECK_INT(GRAB->collision->flags & COLLISION_HIT, 0);
}

TEST(how_a_grabber_moves)
{
    start();
    place(&GRAB_RECORD->motion.speed, 1.0F, 2.0F, 3.0F);
    place(&GRAB_RECORD->motion.accel, 0.1F, 0.2F, 0.3F);
    grabber_move(GRAB, GRAB_RECORD);
    check_point(&GRAB_RECORD->motion.speed, 1.06F, 2.0F, 3.18F);
    check_point(&GRAB->pos, 1.06F, 0.0F, 3.18F);
    check_point(&GRAB_RECORD->motion.accel, 0.0F, 0.0F, 0.0F);
}

TEST(how_a_grabber_keeps_its_height)
{
    start();
    RISEN(GRAB_RECORD) = 1.0F;
    GRAB->pos.y = 5.0F;
    place(&players[0].pos, 0.0F, 5.0F, 29.9F);
    grabber_keep_height(GRAB, GRAB_RECORD);
    CHECK_NEAR(GRAB->pos.y, 6.2F, 0.0001F);
    GRAB->pos.y = 20.0F;
    place(&players[0].pos, 0.0F, 20.0F, 20.0F);
    grabber_keep_height(GRAB, GRAB_RECORD);
    CHECK_NEAR(GRAB->pos.y, 21.0F, 0.0001F);
    players[0].flags |= PLAYER_RECOILING;
    grabber_keep_height(GRAB, GRAB_RECORD);
    CHECK_NEAR(GRAB->pos.y, 20.5F, 0.0001F);
    players[0].flags = 0;
    place(&players[0].pos, 0.0F, 20.5F, 30.0F);
    GRAB_RECORD->ground.sides[SIDE_BELOW].level = -9.8F;
    grabber_keep_height(GRAB, GRAB_RECORD);
    CHECK_NEAR(GRAB->pos.y, 20.2F, 0.0001F);
}

TEST(a_grabber_chases)
{
    enter_grabber(GRABBER_CHASE);
    GRABBER_THRUST(GRAB_RECORD) = 1.0F;
    place(&players[0].pos, 0.0F, 0.0F, -100.0F);
    GRAB->collision->flags |= COLLISION_HIT;
    GRAB->collision->own_shape = 2;
    GRAB->tick = 1;
    TASK_TIMER(GRAB) = 60;
    step_grabber();
    check_point(&GRAB_RECORD->target, 0.0F, 0.0F, -100.0F);
    CHECK_INT(GRAB->ang.y, 0x200);
    CHECK_NEAR(GRAB->pos.x, njCos(0x200), 0.0001F);
    CHECK_NEAR(GRAB->pos.z, -njSin(0x200), 0.0001F);
    CHECK_NEAR(GRAB->pos.y, -0.5F, 0.0001F);
    CHECK_INT(draws, 2);
    CHECK_INT(sounds, 1);
    CHECK_INT(sound_last, SE_GRABBER_CHASE);
    CHECK_INT(sound_id, (int)(size_t)(void *)GRAB);
    CHECK_INT(GRAB->collision->flags & COLLISION_HIT, 0);
    CHECK_INT(registers, 0);
    step_grabber();
    CHECK_INT(registers, 1);
    CHECK_INT(GRAB->mode, GRABBER_CHASE);
    TASK_TIMER(GRAB) = 300;
    step_grabber();
    CHECK_INT(GRAB->mode, GRABBER_CHASE);
    CHECK_INT(work.flags & ROBO_FETCH, 0);
    step_grabber();
    CHECK_INT(GRAB->mode, GRABBER_HOLD);
    CHECK_INT(GRAB_RECORD->last_mode, GRABBER_CHASE);
    CHECK_INT(TASK_TIMER(GRAB), 1);
    CHECK_INT(work.flags & ROBO_FETCH, ROBO_FETCH);
    CHECK_INT(GRAB->flags & GRABBER_CAUGHT, 0);
    CHECK_INT(caught, -1);
}

TEST(a_grabber_catches_a_player)
{
    int shape;

    for (shape = 0; shape < 3; shape++) {
        enter_grabber(GRABBER_CHASE);
        TASK_TIMER(GRAB) = 70;
        hit_task_by(GRAB, COLLISION_PLAYER);
        PLAYER_VARS(&players[0])->player = 1;
        GRAB->collision->own_shape = (Sint16)shape;
        step_grabber();
        CHECK_INT(GRAB->mode, GRABBER_CHASE);
        GRAB->collision->flags |= COLLISION_HIT;
        touching.kind = COLLISION_OBJECT;
        step_grabber();
        CHECK_INT(GRAB->mode, GRABBER_CHASE);
        touching.kind = COLLISION_PLAYER;
        step_grabber();
        if (shape == 2) {
            CHECK_INT(GRAB->mode, GRABBER_CHASE);
            continue;
        }
        CHECK_INT(GRAB->mode, GRABBER_HOLD);
        CHECK_INT(GRAB_RECORD->last_mode, GRABBER_CHASE);
        CHECK_INT(TASK_TIMER(GRAB), 1);
        CHECK_INT(work.flags & ROBO_FETCH, ROBO_FETCH);
        CHECK_INT(GRAB->flags & GRABBER_CAUGHT, GRABBER_CAUGHT);
        CHECK_INT(caught, 1);
        CHECK_INT(caught_mode, PLAYER_MODE_CAUGHT);
    }
}

TEST(a_grabber_holds)
{
    enter_grabber(GRABBER_HOLD);
    GRAB->tick = 1;
    GRAB->ang.y = 0x1000;
    GRAB_RECORD->motion.speed.x = 1.0F;
    GRAB_RECORD->motion.speed.z = 2.0F;
    step_grabber();
    CHECK_INT(GRAB->ang.y, 0xc00);
    check_point(&GRAB->pos, 0.91F, -0.5F, 1.82F);
    CHECK_INT(draws, 2);
    CHECK_INT(registers, 1);
    CHECK_INT(sound_last, SE_GRABBER_HOLD);
    CHECK_INT(sounds, 1);
    CHECK_INT(GRAB->mode, GRABBER_HOLD);
    work.mode = ROBO_CLIMB;
    place(&work.pos, 5.0F, 6.0F, 7.0F);
    step_grabber();
    CHECK_INT(GRAB->mode, GRABBER_RETURN);
    CHECK_INT(GRAB_RECORD->last_mode, GRABBER_HOLD);
    CHECK_INT(TASK_TIMER(GRAB), 1);
    check_point(&GRAB_RECORD->target, 5.0F, 6.0F, 7.0F);
}

TEST(a_grabber_returns)
{
    static const Float away[4] = {20.0F, 19.9F, 10.0F, 9.9F};
    static const Float pushes[4] = {0.4F, 0.2F, 0.2F, 0.0F};
    int i;

    for (i = 0; i < 4; i++) {
        enter_grabber(GRABBER_RETURN);
        GRABBER_THRUST(GRAB_RECORD) = 1.0F;
        record->angles[ROBO_HEAD] = 0x1234;
        GRAB->ang.y = 0x4000;
        place(&GRAB_RECORD->target, 0.0F, 99.0F, -away[i]);
        place(&work.pos, 0.0F, 99.0F, -50.0F);
        step_grabber();
        check_point(&GRAB_RECORD->target, 0.0F, 99.0F, -50.0F);
        CHECK_NEAR(GRAB->pos.y, -0.5F, 0.0001F);
        CHECK_INT(draws, 2);
        CHECK_NEAR(GRAB_RECORD->motion.accel.x, 0.0F, 0.0001F);
        CHECK_NEAR(GRAB_RECORD->motion.accel.z, -pushes[i], 0.0001F);
        CHECK_INT(GRAB->mode, i == 3 ? GRABBER_SETTLE : GRABBER_RETURN);
        if (i == 3) {
            CHECK_INT(GRAB_RECORD->last_mode, GRABBER_RETURN);
            CHECK_INT(TASK_TIMER(GRAB), 1);
            CHECK_INT(GRAB_RECORD->aim_y, 0x1234);
            continue;
        }
        place(&GRAB_RECORD->motion.speed, 0.0F, 0.0F, 0.0F);
        place(&GRAB_RECORD->target, away[i], 99.0F, 0.0F);
        place(&GRAB->pos, 0.0F, 0.0F, 0.0F);
        place(&work.pos, 50.0F, 0.0F, 0.0F);
        place(&GRAB_RECORD->motion.accel, 0.0F, 0.0F, 0.0F);
        GRAB->ang.y = 0;
        step_grabber();
        CHECK_NEAR(GRAB_RECORD->motion.accel.x, pushes[i], 0.0001F);
        CHECK_NEAR(GRAB_RECORD->motion.accel.z, 0.0F, 0.0001F);
    }
}

TEST(a_grabber_settles)
{
    enter_grabber(GRABBER_SETTLE);
    work.flags &= ~ROBO_CARRYING;
    record->angles[ROBO_HEAD] = 0x1000;
    BOB(record) = 1.0F;
    place(&work.pos, 5.0F, 4.0F, 5.0F);
    step_grabber();
    CHECK_INT(GRAB->ang.y, 0x200);
    check_point(&GRAB->pos, 0.1F, 0.07F, 0.1F);
    CHECK_INT(puff_count, 0);
    CHECK_INT(draws, 2);
    place(&GRAB->pos, 10.0F, 6.0F, 10.0F); /* 1 above its spot */
    step_grabber();
    check_point(&GRAB->pos, 9.9F, 5.93F, 9.9F);
    CHECK_INT(puff_count, 0);
    step_grabber();
    check_point(&GRAB->pos, 9.8F, 5.9F, 9.8F);
    CHECK_INT(puff_count, 8);
    CHECK_INT(GRAB->mode, GRABBER_SETTLE);
    CHECK_INT(sounds, 0);
    place(&GRAB->pos, 5.3F, 5.0F, 5.4F); /* just 0.5 off */
    step_grabber();
    CHECK_INT(GRAB->mode, GRABBER_SETTLE);
    place(&GRAB->pos, 5.2F, 4.8F, 4.7F);
    step_grabber();
    CHECK_INT(GRAB->mode, GRABBER_WAIT);
    CHECK_INT(GRAB_RECORD->last_mode, GRABBER_SETTLE);
    CHECK_INT(TASK_TIMER(GRAB), 1);
    CHECK_INT(work.flags & ROBO_CARRYING, ROBO_CARRYING);
    CHECK_INT(sounds, 1);
    CHECK_INT(sound_last, SE_RISE);
}

TEST(a_grabbers_beam)
{
    int i, slow = 0, fast = 0;

    start();
    place(&GRAB->pos, 1.0F, 2.0F, 3.0F);
    for (i = 0; i < 17; i++) {
        CHECK_INT(grabber_shine_beam(GRABBER, GRAB_RECORD), FALSE);
        CHECK_INT(made - 1, i == 16 ? 5 : (i + 1) / 5);
    }
    CHECK_INT(GRAB->tick, 0);
    for (i = 1; i < made; i++) {
        check_point(&works[i].pos, 1.0F, 3.0F, 3.0F);
        CHECK_INT(TASK_TIMER(&works[i]), 0);
        if (tasks[i].step == grabber_beam_slow_step) {
            slow++;
            CHECK_FLOAT(BEAM_SIZE(&works[i]), 0.6F);
        } else {
            CHECK_PTR(tasks[i].step, grabber_beam_fast_step);
            fast++;
            CHECK_FLOAT(BEAM_SIZE(&works[i]), 0.56F);
        }
    }
    CHECK_INT(slow, 1);
    CHECK_INT(fast, 4);
    room = made;
    GRAB->tick = 16;
    CHECK_INT(grabber_shine_beam(GRABBER, GRAB_RECORD), FALSE);
    CHECK_INT(GRAB->tick, 0);
}

static void check_beam(int kind, int at, Float size, Float alpha)
{
    CHECK_PTR(drawn[at].what, &grabber_beam_sprite);
    CHECK_FLOAT(drawn[at].frame, kind == 0 ? 1.0F : 0.0F);
    CHECK_NEAR(drawn[at].material[0], alpha, 0.0001F);
    CHECK_FLOAT(drawn[at].material[1], kind == 0 ? 1.0F : 0.4F);
    CHECK_FLOAT(drawn[at].material[2], kind == 0 ? 1.0F : 0.4F);
    CHECK_FLOAT(drawn[at].material[3], 1.0F);
    check_point(&drawn[at].x, size, 0.0F, 0.0F);
    check_point(&drawn[at].y, 0.0F, 0.0F, -size);
    CHECK_INT(blend_modes[0], NJD_COLOR_BLENDING_SRCALPHA);
    CHECK_INT(blend_modes[1], NJD_COLOR_BLENDING_ONE);
    CHECK_INT(sprite_flags, NJD_SPRITE_ALPHA | NJD_SPRITE_COLOR);
    CHECK_INT(_stack_size_, DEPTH);
}

TEST(a_beams_pieces)
{
    int kind, i;
    static const int bright[2] = {100, 24};
    static const Float sinks[2] = {0.25F, 0.7F};
    static const Float grows[2] = {0.007F, 0.018F};

    for (kind = 0; kind < 2; kind++) {
        struct task *piece;
        struct task_work *of;

        start();
        piece = task_create_child(TASK_WORK,
                                  kind == 0 ? grabber_beam_slow_step
                                            : grabber_beam_fast_step,
                                  GRABBER);
        of = piece->work;
        place(&of->pos, 9.0F, 10.0F, 9.0F);
        BEAM_SIZE(of) = 2.0F;
        place(&GRAB->pos, 1.0F, 2.0F, 3.0F);
        blend_modes[0] = blend_modes[1] = 0;
        piece->step(piece);
        CHECK_INT(of->submode, BEAM_RUN);
        check_point(&of->pos, 1.0F, 10.0F - sinks[kind], 3.0F);
        CHECK_INT(draws, 1);
        check_point(&drawn[0].at, 1.0F, 10.0F - sinks[kind], 3.0F);
        check_beam(kind, 0, 2.0F, 1.5F);
        CHECK_NEAR(BEAM_SIZE(of), 2.0F + grows[kind], 0.0001F);
        BEAM_SIZE(of) = 3.0F;
        blend_modes[0] = blend_modes[1] = 0;
        piece->draw(piece);
        CHECK_INT(draws, 2);
        check_point(&drawn[1].at, 1.0F, 10.0F - sinks[kind], 3.0F);
        check_beam(kind, 1, 3.0F, 1.5F);
        CHECK_FLOAT(view_radius, 10.0F);
        in_view = FALSE;
        piece->draw(piece);
        CHECK_INT(draws, 2);
        /* it fades from its hundredth step, or its twenty-fourth */
        for (i = 1; kills == 0; i++) {
            CHECK(i < 200);
            piece->step(piece);
            CHECK_NEAR(BEAM_ALPHA(of),
                       i < bright[kind] ? 1.5F
                                        : 1.4F - ((i - bright[kind]) * 0.1F),
                       0.001F);
        }
        CHECK_NEAR(i, bright[kind] + 16, 1);
        draws = 0;
        of->submode = 2;
        piece->step(piece);
        CHECK_INT(draws, 0);
    }
}

/* what the steps' first lines read of player 0, they leave alone */
TEST(a_robo_leaves_the_players_mode)
{
    enter(ROBO_CRUISE);
    players[0].mode = 9;
    step();
    step_grabber();
    CHECK_INT(players[0].mode, 9);
}

TEST(just_at_a_robos_bounds)
{
    enter(ROBO_SWING);
    work.submode = SWING_OUT;
    record->frame = just_before(29.0F, 0.45F);
    robo_swing(&work, record);
    CHECK_FLOAT(record->frame, 29.0F);
    CHECK_INT(work.submode, SWING_OUT);
    enter(ROBO_HOVER);
    work.flags |= ROBO_LEANING;
    record->angles[ROBO_PITCH] = HOVER_PITCH - 1 + 0x44;
    step();
    CHECK_INT(record->angles[ROBO_PITCH], HOVER_PITCH);
    CHECK_INT(work.flags & ROBO_LEANING, 0);
    enter(ROBO_RISE);
    record->angles[ROBO_PITCH] = 0x50;
    record->angles[ROBO_BOB] = 0x100;
    record->frame = 9.0F;
    LIFT(record) = 2.1F;
    TASK_TIMER(&work) = 50;
    work.tick = 99;
    step();
    CHECK_INT(record->angles[ROBO_PITCH], 0);
    CHECK_INT(record->angles[ROBO_BOB], 0x290);
    CHECK_FLOAT(record->frame, 9.0F);
    CHECK_FLOAT(LIFT(record), 2.1F);
    CHECK_INT(puff_count, 3);
    enter(ROBO_AIM);
    SPIN(record) = 0x80;
    record->angles[ROBO_PITCH] = (Sint16)AIM_PITCH - 1 + 0x100;
    record->angles[ROBO_BOB] = 0x100;
    record->frame = 15.0F;
    LIFT(record) = 1.5F;
    step();
    CHECK_INT(SPIN(record), 0);
    CHECK_INT((Uint16)record->angles[ROBO_PITCH], AIM_PITCH);
    CHECK_INT(record->angles[ROBO_BOB], 0x3900);
    CHECK_FLOAT(record->frame, 15.0F);
    CHECK_FLOAT(LIFT(record), 1.5F);
    enter(ROBO_BRAKE);
    record->angles[ROBO_PITCH] = BRAKE_PITCH + 1 - 0x400;
    record->angles[ROBO_BOB] = 0x100;
    record->frame = 8.0F;
    LIFT(record) = 2.0F;
    step();
    CHECK_INT(record->angles[ROBO_PITCH], BRAKE_PITCH);
    CHECK_INT(record->angles[ROBO_BOB], 0x600);
    CHECK_FLOAT(record->frame, 8.0F);
    CHECK_FLOAT(LIFT(record), 2.0F);
    enter(ROBO_CLIMB);
    work.flags &= ~ROBO_CARRYING;
    GRAB->mode = GRABBER_IDLE;
    record->angles[ROBO_PITCH] = 0xaf;
    record->angles[ROBO_BOB] = record->angles[ROBO_BEAT] = 0x100;
    step();
    CHECK_INT(record->angles[ROBO_PITCH], 0);
    CHECK_INT(record->angles[ROBO_BOB], 0x500);
    CHECK_INT(record->angles[ROBO_BEAT], 0x400);
}

/* a half of thrust, an eighth of a turn */
TEST(how_a_robo_speeds_up)
{
    static const int modes[2] = {ROBO_CRUISE, ROBO_SWOOP};
    int i;

    for (i = 0; i < 2; i++) {
        Float push = 0.35355F * (i == 0 ? 0.02F : 1.0F);

        enter(modes[i]);
        GRAB->mode = GRABBER_IDLE;
        place(&GRAB->pos, 100.0F, 0.0F, -100.0F);
        THRUST(record) = 0.5F;
        work.ang.y = 0x2000;
        record->angles[ROBO_BOB] = record->angles[ROBO_BEAT] = 0x100;
        step();
        CHECK_NEAR(work.pos.x, push, 0.00002F);
        CHECK_NEAR(work.pos.z, -push, 0.00002F);
        CHECK_INT(record->angles[ROBO_BOB], i == 0 ? 0x2b0 : 0x3900);
        CHECK_INT(record->angles[ROBO_BEAT], i == 0 ? 0x400 : 0x100);
    }
    enter(ROBO_WATCH);
    GRAB->mode = GRABBER_IDLE;
    record->angles[ROBO_BOB] = record->angles[ROBO_BEAT] = 0x100;
    step();
    CHECK_INT(record->angles[ROBO_BOB], 0x2b0);
    CHECK_INT(record->angles[ROBO_BEAT], 0x320);
}

TEST(how_near_things_are_away_from_the_origin)
{
    enter(ROBO_SWOOP);
    GRAB->mode = GRABBER_IDLE;
    THRUST(record) = 0.0F;
    place(&work.pos, 100.0F, 0.0F, 200.0F);
    place(&GRAB->pos, 110.0F, 0.0F, 211.0F);
    step();
    CHECK_INT(work.mode, ROBO_BRAKE);
    enter_grabber(GRABBER_RETURN);
    place(&GRAB->pos, 100.0F, 0.0F, 200.0F);
    place(&GRAB_RECORD->target, 105.0F, 0.0F, 206.0F);
    step_grabber();
    CHECK_INT(GRAB->mode, GRABBER_SETTLE);
}

TEST(just_at_a_grabbers_bounds)
{
    int i;

    enter_grabber(GRABBER_RISE);
    GRAB_RECORD->ground.sides[SIDE_BELOW].level = -31.0F;
    GRAB->pos.y = -1.0F;
    TASK_TIMER(GRAB) = 20;
    step_grabber();
    CHECK_INT(GRAB->mode, GRABBER_CHASE);
    CHECK_FLOAT(GRAB->pos.y, -1.0F);
    /* just on its spot, 5 on each axis */
    enter_grabber(GRABBER_SETTLE);
    BOB(record) = 1.0F;
    place(&work.pos, 5.0F, 4.0F, 5.0F);
    place(&GRAB->pos, 5.0F, 5.0F, 5.0F);
    step_grabber();
    check_point(&GRAB->pos, 4.9F, 4.97F, 4.9F);
    CHECK_INT(puff_count, 8);
    CHECK_INT(GRAB->mode, GRABBER_WAIT);
    /* and off it on one alone */
    for (i = 0; i < 3; i++) {
        enter_grabber(GRABBER_SETTLE);
        BOB(record) = 1.0F;
        place(&work.pos, 5.0F, 4.0F, 5.0F);
        place(&GRAB->pos, i == 0 ? 4.5F : 5.0F, i == 1 ? 3.0F : 5.0F,
              i == 2 ? 3.0F : 5.0F);
        step_grabber();
        CHECK_INT(GRAB->mode, GRABBER_SETTLE);
    }
}

/* one whose fade comes just to 0 */
TEST(a_beam_just_gone)
{
    int kind;

    for (kind = 0; kind < 2; kind++) {
        struct task *piece;

        start();
        piece = task_create_child(TASK_WORK,
                                  kind == 0 ? grabber_beam_slow_step
                                            : grabber_beam_fast_step,
                                  GRABBER);
        TASK_TIMER(piece->work) = 150;
        BEAM_ALPHA(piece->work) = 0.1F;
        piece->step(piece);
        CHECK_FLOAT(BEAM_ALPHA(piece->work), 0.0F);
        CHECK_INT(kills, 0);
    }
}
