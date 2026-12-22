/* modules/stg09/flipper.c: the pinball tables' flippers */
#include "check.h"

#include "stg09/flipper.c"

#include "src/object/objects.h"

static PDS_PERIPHERAL pads[2];
static NJS_MODEL left_model, right_model;
static int speeds_set;

void casino_set_texture(int textures)
{
    CHECK_INT(textures, CASINO_TEXTURES_ACTS_34);
}

void object_clear_touch(struct task_work *work, struct task_motion *motion)
{
    CHECK_PTR(motion, NULL);
    work->collision->flags &= ~COLLISION_HIT;
}

Angle angle_difference(Angle from, Angle to)
{
    return (Sint16)(to - from);
}

Bool matrix_push_unit(void)
{
    njPushMatrix(NULL);
    njUnitMatrix(NULL);
    return TRUE;
}

void player_set_speed(Uint8 player, Float x, Float y, Float z)
{
    CHECK_INT(player, 0);
    speeds_set++;
    place(&player_motion[0]->speed, x, y, z);
}

#define SPEED (player_motion[0]->speed)
#define LEFT 0
#define RIGHT 1

/* the left flipper's blade swings from 38.5 degrees behind x to 29 ahead, and
 * the right's is its mirror image */
static void begin(int side)
{
    world_begin();
    PLAYER(0)->collision = &players[0].collision;
    players[0].collision.shapes = players[0].shapes;
    memset(pads, 0, sizeof pads);
    per_info[0] = &pads[0];
    per_info[1] = &pads[1];
    flipper_left_object.model = &left_model;
    flipper_right_object.model = &right_model;
    memset(&WORK->ang, 0, sizeof WORK->ang);
    place(&WORK->scl, 0.0F, 0.0F, 0.0F);
    character = CHARACTER_SONIC;
    VARS(WORK)->swing = 5;
    (side == LEFT ? flipper_left_step : flipper_right_step)(SELF);
    CHECK_INT(VARS(WORK)->swing, 0);
    place(&SPEED, 0.0F, 0.0F, 0.0F);
    draws = registers = speeds_set = 0;
}

static void press(int pad, Uint32 buttons)
{
    pads[0].on = pads[1].on = 0;
    pads[pad].on = buttons;
}

TEST(how_each_starts)
{
    begin(LEFT);
    CHECK_INT(WORK->flags, FLIPPER_LEFT);
    CHECK_PTR(VARS(WORK)->model, &left_model);
    CHECK_INT(WORK->collision->count, 2);
    flipper_left_x_step(SELF);
    CHECK_INT(WORK->flags, FLIPPER_LEFT | 0x200);
    CHECK_PTR(SELF->step, flipper_left_run);
    begin(RIGHT);
    CHECK_INT((Uint16)WORK->flags, FLIPPER_RIGHT);
    CHECK_PTR(VARS(WORK)->model, &right_model);
    flipper_right_x_step(SELF);
    CHECK_INT((Uint16)WORK->flags, FLIPPER_RIGHT | 0x200);
    CHECK_PTR(SELF->step, flipper_right_run);
    SELF->destructor(SELF);
    CHECK_LOG("%s", "");
}

TEST(it_swings_up_slowing_and_falls_back)
{
    static const Angle up[] = {0xc00,  0x1800, 0x2000, 0x2800,
                               0x2c00, 0x3000, 0x3000, 0x3000};
    static const Angle down[] = {0x2f00, 0x2e00, 0x2d00, 0x2c00, 0x2800, 0x2400,
                                 0x2000, 0x1800, 0x1000, 0x400,  0,      0};
    int side, i;

    for (side = 0; side < 2; side++) {
        int sign = side == LEFT ? 1 : -1;

        begin(side);
        press(0, side == LEFT ? PDD_DGT_TL : PDD_DGT_TR);
        for (i = 0; i < 8; i++) {
            SELF->step(SELF);
            CHECK_INT(VARS(WORK)->swing, sign * up[i]);
            /* it is all the way up only once it would pass the end */
            CHECK_INT((WORK->flags & FLIPPER_UP) != 0, i >= 6);
            if (i == 0) {
                CHECK_LOG("sound 246;");
            }
        }
        press(0, side == LEFT ? PDD_DGT_TR : PDD_DGT_TL); /* the other's */
        for (i = 0; i < 12; i++) {
            SELF->step(SELF);
            CHECK_INT(VARS(WORK)->swing, sign * down[i]);
            CHECK_INT(WORK->flags & FLIPPER_UP, 0);
        }
        CHECK_LOG("%s", "");
        CHECK_INT(registers, 20);
        CHECK_INT(draws, 20);
        CHECK_POPPED();
    }
}

TEST(its_scale_speeds_it)
{
    int side;

    for (side = 0; side < 2; side++) {
        int sign = side == LEFT ? 1 : -1;

        begin(side);
        WORK->scl.x = 1.0F;
        press(0, PDD_DGT_TA);
        SELF->step(SELF);
        CHECK_INT(VARS(WORK)->swing, sign * 0x1800);
        CHECK_LOG("sound 246;");
        SELF->step(SELF);
        CHECK_INT(VARS(WORK)->swing, sign * 0x2800);
        SELF->step(SELF);
        CHECK_INT(VARS(WORK)->swing, sign * 0x3000);
        CHECK_INT(WORK->flags & FLIPPER_UP, 0);
    }
}

/* the second pad works them only for Sonic with a second player there */
TEST(whose_pads_work_it)
{
    static const Uint32 own[2] = {PDD_DGT_TL, PDD_DGT_TR};
    int side, way;

    for (side = 0; side < 2; side++) {
        for (way = 0; way < 12; way++) {
            int pad = way & 1;
            Bool alone = way >= 4 && way < 8, other = way >= 8;

            begin(side);
            if (alone) {
                player_work[1] = NULL;
            }
            if (other) {
                character = CHARACTER_SONIC + 1;
            }
            press(pad, way & 2 ? PDD_DGT_TA : own[side]);
            SELF->step(SELF);
            CHECK_INT(VARS(WORK)->swing != 0, pad == 0 || (!alone && !other));
            begin(side);
            if (alone) {
                player_work[1] = NULL;
            }
            press(pad, ~(PDD_DGT_TA | own[side]));
            SELF->step(SELF);
            CHECK_INT(VARS(WORK)->swing, 0);
        }
    }
}

TEST(the_blade_and_its_box_turn_together)
{
    begin(LEFT);
    VARS(WORK)->swing = 0x1b60; /* along x */
    flipper_move_shape(SELF);
    CHECK_INT(WORK->collision->shapes->ang.y, 0);
    CHECK_VEC(WORK->collision->shapes->center, 14.0F, 0.0F, 0.0F, 1e-4F);
    VARS(WORK)->swing = 0x5b60;
    WORK->ang.y = 0x4000; /* the box's own turn is left to its shape */
    flipper_move_shape(SELF);
    CHECK_VEC(WORK->collision->shapes->center, 0.0F, 0.0F, -14.0F, 1e-4F);
    WORK->ang.x = 0x4000;
    flipper_move_shape(SELF);
    CHECK_VEC(WORK->collision->shapes->center, 0.0F, 14.0F, 0.0F, 1e-4F);
    WORK->ang.z = 0x4000;
    flipper_move_shape(SELF);
    CHECK_VEC(WORK->collision->shapes->center, -14.0F, 0.0F, 0.0F, 1e-4F);
    VARS(WORK)->swing = 0x4000;
    SELF->draw(SELF); /* half a turn, then x, then z */
    CHECK_PTR(drawn[0].what, &left_model);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_VEC(drawn[0].x, 0.0F, -1.0F, 0.0F, 1e-4F);
    CHECK_VEC(drawn[0].z, -1.0F, 0.0F, 0.0F, 1e-4F);
    begin(RIGHT);
    VARS(WORK)->swing = -0x1b60;
    flipper_move_shape(SELF);
    CHECK_VEC(WORK->collision->shapes->center, -14.0F, 0.0F, 0.0F, 1e-4F);
    CHECK_POPPED();
}

/* stand the blade along x, the left's ahead and the right's behind, with
 * player 0 at x, z from the pivot a step ago and 10 from it now */
static void bat(int side, Float x, Float z, Angle turn, Float speed_x,
                Float speed_z)
{
    begin(side);
    VARS(WORK)->swing = side == LEFT ? 0x1b60 : -0x1b60;
    place(&player_before, 10.0F + x, 20.0F, 30.0F + z);
    place(&PLAYER(0)->pos, 16.0F, 20.0F, 38.0F);
    place(&SPEED, speed_x, 0.0F, speed_z);
    flipper_bat(WORK, turn);
    CHECK_INT(history_asked, 1);
    CHECK_INT(speeds_set, 1);
    CHECK_POPPED();
}

/* turning an eighth, 10 * 0.5 * 8.3 */
#define PUSH 41.5F

TEST(it_bats_a_player_off_its_face)
{
    int side;

    for (side = 0; side < 2; side++) {
        Float x = side == LEFT ? 10.0F : -10.0F;
        Angle turn = side == LEFT ? 0x2000 : -0x2000;
        Float lean = 0.0F;

        /* the push's own turn is half the blade's, but at most the player's
         * angle from the left's blade. the right's is measured from the
         * wrong end of its blade, so nothing limits it */
        if (side == RIGHT) {
            lean = 0.38268F;
        }
        /* moving into the blade: half as fast back, and the push */
        bat(side, x, 0.0F, turn, 0.0F, 2.0F);
        if (side == LEFT) {
            CHECK_VEC(SPEED, 0.0F, 0.0F, -PUSH - 1.0F, 0.01F);
        } else {
            /* 2 into the face is 1.84776 along its normal, 0.76537 across */
            CHECK_NEAR(SPEED.x,
                       (lean * (PUSH + 0.92388F)) + (0.76537F * 0.92388F),
                       0.01F);
            CHECK_NEAR(SPEED.z,
                       (-0.92388F * (PUSH + 0.92388F)) + (0.76537F * lean),
                       0.01F);
        }
    }
    /* moving away: whichever is faster */
    bat(LEFT, 10.0F, 0.0F, 0x2000, 0.0F, -2.0F);
    CHECK_VEC(SPEED, 0.0F, 0.0F, -PUSH, 0.01F);
    bat(LEFT, 10.0F, 0.0F, 0x2000, 0.0F, -50.0F);
    CHECK_VEC(SPEED, 0.0F, 0.0F, -50.0F, 0.01F);
    /* along the blade it keeps up to 1, or 0.81 of more */
    bat(LEFT, 10.0F, 0.0F, 0x2000, 0.9F, 2.0F);
    CHECK_VEC(SPEED, 0.9F, 0.0F, -PUSH - 1.0F, 0.01F);
    bat(LEFT, 10.0F, 0.0F, 0x2000, 2.0F, 2.0F);
    CHECK_VEC(SPEED, 1.62F, 0.0F, -PUSH - 1.0F, 0.01F);
}

TEST(a_falling_blade_pulls_the_player_after_it)
{
    bat(LEFT, 10.0F, 0.0F, -0x2000, 0.0F, -2.0F);
    CHECK_VEC(SPEED, 0.0F, 0.0F, PUSH, 0.01F);
    bat(LEFT, 10.0F, 0.0F, -0x2000, 0.0F, 2.0F);
    CHECK_VEC(SPEED, 0.0F, 0.0F, PUSH, 0.01F);
    bat(LEFT, 10.0F, 0.0F, -0x2000, 0.0F, 60.0F);
    CHECK_VEC(SPEED, 0.0F, 0.0F, 60.0F, 0.01F);
    /* a still one leaves it be, even as it moves into the blade */
    bat(LEFT, 10.0F, 0.0F, 0, 0.5F, 2.0F);
    CHECK_VEC(SPEED, 0.5F, 0.0F, 2.0F, 0.01F);
}

TEST(the_push_leans_toward_the_player)
{
    /* 0x1000 is half the turn, and the player stands past it: 22.5 degrees */
    bat(LEFT, 10.0F, -10.0F, 0x2000, 0.0F, 0.0F);
    CHECK_VEC(SPEED, -0.38268F * PUSH, 0.0F, -0.92388F * PUSH, 0.02F);
    /* not past it: its own 5.71 degrees */
    bat(LEFT, 10.0F, -1.0F, 0x2000, 0.0F, 0.0F);
    CHECK_VEC(SPEED, -0.0995F * PUSH, 0.0F, -0.99504F * PUSH, 0.02F);
    /* falling, it leans the other way, no further */
    bat(LEFT, 10.0F, -1.0F, -0x2000, 0.0F, 0.0F);
    CHECK_VEC(SPEED, -0.0995F * PUSH, 0.0F, 0.99504F * PUSH, 0.02F);
    /* behind the blade by more than 15 degrees, it goes the other way */
    bat(LEFT, 10.0F, 10.0F, 0x2000, 0.0F, 0.0F);
    CHECK_VEC(SPEED, 0.38268F * PUSH, 0.0F, 0.92388F * PUSH, 0.02F);
    bat(LEFT, 10.0F, 2.6F, 0, 0.0F, 0.0F);
    bat(LEFT, 10.0F, 2.6F, 0x2000, 0.0F, 0.0F);
    CHECK(SPEED.z < 0.0F);
    bat(LEFT, 10.0F, 2.8F, 0x2000, 0.0F, 0.0F);
    CHECK(SPEED.z > 0.0F);
    bat(RIGHT, -10.0F, 2.6F, -0x2000, 0.0F, 0.0F);
    CHECK(SPEED.z < 0.0F);
    bat(RIGHT, -10.0F, 2.8F, -0x2000, 0.0F, 0.0F);
    CHECK(SPEED.z > 0.0F);
}

TEST(a_tilted_blade_bats_in_its_own_plane)
{
    begin(LEFT);
    WORK->ang.z = 0x4000;
    WORK->ang.y = 0x1b60;
    WORK->scl.x = 1.0F; /* twice as hard */
    place(&player_before, 10.0F, 30.0F, 30.0F); /* the blade runs along y */
    PLAYER(0)->pos = player_before;
    flipper_bat(WORK, 0x2000);
    CHECK_VEC(SPEED, 0.0F, 0.0F, -2.0F * PUSH, 0.05F);
    WORK->ang.z = 0;
    WORK->ang.x = 0x4000; /* the face looks up */
    place(&player_before, 20.0F, 20.0F, 30.0F);
    PLAYER(0)->pos = player_before;
    place(&SPEED, 0.0F, 0.0F, 0.0F);
    flipper_bat(WORK, 0x2000);
    CHECK_NEAR(fabsf(SPEED.y), 2.0F * PUSH, 0.05F);
    CHECK_NEAR(SPEED.z, 0.0F, 0.05F);
}

TEST(a_touch_bats_by_the_steps_swing)
{
    int side;

    for (side = 0; side < 2; side++) {
        Float x = side == LEFT ? 20.0F : 0.0F;

        begin(side);
        place(&player_before, x, 20.0F, 30.0F);
        PLAYER(0)->pos = player_before;
        press(0, PDD_DGT_TA);
        SELF->step(SELF);
        CHECK_INT(speeds_set, 0);
        touch(WORK->collision, &players[0].task);
        SELF->step(SELF); /* 0xc00 on */
        CHECK_INT(speeds_set, 1);
        CHECK_NEAR(sqrtf((SPEED.x * SPEED.x) + (SPEED.z * SPEED.z)),
                   10.0F * 0.29028F * 0.29028F * 8.3F, 0.02F);
        CHECK_INT(WORK->collision->flags & COLLISION_HIT, 0);
    }
}

static Float slowed(Float speed, Float away, Uint32 flags, int kind)
{
    begin(LEFT);
    WORK->flags |= flags;
    place(&PLAYER(0)->pos, 10.0F, 20.0F + away, 30.0F);
    place(&SPEED, 0.0F, speed, 0.0F);
    touch(WORK->collision, &players[0].task);
    toucher.kind = kind;
    flipper_slow_player(SELF);
    CHECK_INT(speeds_set, SPEED.y != speed);
    return SPEED.y;
}

TEST(all_the_way_up_it_slows_who_stands_on_it)
{
    CHECK_NEAR(slowed(2.0F, 5.0F, FLIPPER_UP, COLLISION_PLAYER), 1.8F, 1e-4F);
    CHECK_NEAR(slowed(-0.61F, 1.0F, FLIPPER_UP, COLLISION_PLAYER), -0.549F,
               1e-4F);
    CHECK_FLOAT(slowed(0.6F, 5.0F, FLIPPER_UP, COLLISION_PLAYER), 0.6F);
    CHECK_FLOAT(slowed(0.01F, 5.0F, FLIPPER_UP, COLLISION_PLAYER), 0.01F);
    CHECK_FLOAT(slowed(2.0F, 0.99F, FLIPPER_UP, COLLISION_PLAYER), 2.0F);
    CHECK_FLOAT(slowed(2.0F, 5.0F, 0, COLLISION_PLAYER), 2.0F);
    CHECK_FLOAT(slowed(2.0F, 5.0F, FLIPPER_UP, COLLISION_OBJECT), 2.0F);
    begin(LEFT);
    WORK->flags |= FLIPPER_UP;
    place(&SPEED, 0.0F, 2.0F, 0.0F);
    flipper_slow_player(SELF);
    CHECK_FLOAT(SPEED.y, 2.0F);
}
