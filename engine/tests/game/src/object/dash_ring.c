/* src/object/dash_ring.c: the ring that carries a player to its target */
#include "check.h"

#include "object/dash_ring.c"

#include "src/object/objects.h"

static int near; /* what players_near finds */
static struct angles aim;
static NJS_VECTOR arrow;
static int arrows;

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_FLOAT(range, 2250000.0F);
    return leaves;
}

void object_step_draw(struct task *task)
{
    task->draw(task);
}

void arrow_draw(NJS_POINT3 *pos, NJS_VECTOR *vector)
{
    arrows++;
    arrow = *vector;
}

void vector_between(const NJS_VECTOR *from, const NJS_VECTOR *to,
                    NJS_VECTOR *out)
{
    out->x = to->x - from->x;
    out->y = to->y - from->y;
    out->z = to->z - from->z;
}

void vector_aim_z(NJS_VECTOR *vector, Angle *ang_x, Angle *ang_y)
{
    *ang_x = aim.x;
    *ang_y = aim.y;
}

int players_near(NJS_POINT3 *pos, Float range)
{
    CHECK_FLOAT(range, 900.0F);
    return near;
}

static struct task *carriers[2];

static void begin(void)
{
    world_begin();
    dash_ring_step(SELF);
    CHECK_INT(WORK->mode, DASH_RING_RUN);
    CHECK_INT(made, 3);
    carriers[0] = &MADE(0)->task;
    carriers[1] = &MADE(1)->task;
}

TEST(makes_a_carrier_for_each_player)
{
    begin();
    CHECK_PTR(VARS(WORK)->object, &dash_ring_object);
    CHECK_INT(CARRIER(carriers[0]->work)->player, 0);
    CHECK_INT(CARRIER(carriers[1]->work)->player, 1);
    CHECK_FLOAT(carriers[0]->work->scl.x, NO_TARGET_DISTANCE);
    CHECK_VEC(carriers[1]->work->pos, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_INT(draws, 1);
    CHECK_INT(arrows, 0);
    dash_ring_step(SELF);
    CHECK_LOG("step children;");
    SELF->destructor(SELF);
}

TEST(aims_at_its_target)
{
    world_begin();
    place(&WORK->scl, 10.0F, 320.0F, 430.0F); /* 300 and 400 off */
    aim.x = 0x111;
    aim.y = 0x222;
    dash_ring_step(SELF);
    CHECK_INT(WORK->ang.x, 0x111);
    CHECK_INT(WORK->ang.y, 0x222);
    CHECK_FLOAT(MADE(0)->body.work.scl.x, 500.0F);
    CHECK_INT(MADE(0)->body.work.ang.y, 0x222);
}

TEST(carries_no_farther_than_1500)
{
    world_begin();
    place(&WORK->scl, 0.0F, 9000.0F, 0.0F);
    CHECK_FLOAT(dash_ring_aim(SELF), MAX_DISTANCE);
}

TEST(dies_when_a_carrier_cant_be_made)
{
    world_begin();
    no_tasks = TRUE;
    dash_ring_step(SELF);
    CHECK_LOG("kill;");
    CHECK_INT(draws, 0);
}

TEST(does_nothing_once_it_leaves)
{
    world_begin();
    leaves = TRUE;
    dash_ring_step(SELF);
    CHECK_INT(WORK->mode, DASH_RING_INIT);
}

TEST(the_open_editor_shows_the_carry)
{
    begin();
    edit_mode = 1;
    editing = TRUE;
    WORK->ang.y = 0x4000;
    dash_ring_step(SELF);
    CHECK_LOG("print %d Target Position;step children;", EDITOR_ROW_SCL_X);
    CHECK_INT(arrows, 1);
    CHECK_VEC(arrow, -400.0F, 0.0F, 0.0F, 0.01F);
    edit_mode = 2;
    dash_ring_step(SELF);
    CHECK_INT(arrows, 1);
    CHECK_POPPED();
}

TEST(draws_turned_and_only_in_view)
{
    begin();
    WORK->ang.z = 0x4000;
    dash_ring_draw(SELF);
    CHECK_PTR(drawn[1].what, &dash_ring_object);
    CHECK_VEC(drawn[1].at, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_VEC(drawn[1].x, 0.0F, 1.0F, 0.0F, 1.0e-4F);
    out_of_view = TRUE;
    dash_ring_draw(SELF);
    CHECK_INT(draws, 2);
    CHECK_POPPED();
}

TEST(each_carrier_takes_its_own_player)
{
    begin();
    present[1] = TRUE;
    near = 0;
    dash_ring_carrier_step(carriers[0]);
    near = 2;
    dash_ring_carrier_step(carriers[0]);
    near = 1;
    dash_ring_carrier_step(carriers[1]);
    CHECK_LOG("%s", "");
    near = 3;
    dash_ring_carrier_step(carriers[0]);
    dash_ring_carrier_step(carriers[1]);
    CHECK_LOG("stop 0;sound %d;stop 1;sound %d;", SE_DASH_RING, SE_DASH_RING);
    CHECK_PTR(CARRIER(carriers[1]->work)->player_task, &players[1].task);
    CHECK_INT(carriers[0]->work->mode, CARRIER_CARRY);
}

TEST(carries_tails_and_knuckles_in_their_own_modes)
{
    begin();
    near = 1;
    character = CHARACTER_TAILS;
    dash_ring_carrier_step(carriers[0]);
    CHECK_LOG("stop 0;sound %d;mode 0 %d;", SE_DASH_RING, PLAYER_MODE_HOVER);
    carriers[0]->work->mode = CARRIER_WAIT;
    character = CHARACTER_KNUCKLES;
    dash_ring_carrier_step(carriers[0]);
    CHECK_LOG("stop 0;sound %d;mode 0 %d;", SE_DASH_RING, PLAYER_MODE_STILL);
}

TEST(carries_the_player_out_along_minus_z)
{
    struct task_work *carrier;
    Float z;
    Float last;
    int steps;

    begin();
    carrier = carriers[0]->work;
    near = 1;
    dash_ring_carrier_step(carriers[0]);
    world_log[0] = 0;
    PLAYER(0)->pos = WORK->pos;
    player_before = WORK->pos;
    dash_ring_carrier_step(carriers[0]);
    CHECK_LOG("place 0;");
    /* 400 by the sine of 512 */
    CHECK_VEC(PLAYER(0)->pos, 10.0F, 20.0F, 30.0F - 19.627F, 0.01F);
    CHECK_VEC(player_motion[0]->speed, 0.0F, 0.0F, -19.627F, 0.01F);
    last = 19.627F;
    for (steps = 1; carrier->mode == CARRIER_CARRY; steps++) {
        CHECK(steps < 40);
        z = PLAYER(0)->pos.z;
        player_before = PLAYER(0)->pos;
        dash_ring_carrier_step(carriers[0]);
        if (carrier->mode == CARRIER_CARRY) {
            CHECK(z - PLAYER(0)->pos.z >= LEAST_MOVE);
            CHECK(z - PLAYER(0)->pos.z < last);
            last = z - PLAYER(0)->pos.z;
        } else {
            CHECK_FLOAT(PLAYER(0)->pos.z, z);
        }
    }
    CHECK(PLAYER(0)->pos.z < 30.0F - 390.0F);
    CHECK(strstr(world_log, "mode 0 ") != NULL);
    CHECK_FLOAT(carrier->scl.y, 0.0F);
    CHECK_INT(CARRIER(carrier)->phase, 0);
    CHECK_POPPED();
}

TEST(carries_along_the_carriers_angles)
{
    begin();
    carriers[0]->work->ang.y = 0x4000;
    near = 1;
    dash_ring_carrier_step(carriers[0]);
    dash_ring_carrier_step(carriers[0]);
    CHECK_VEC(PLAYER(0)->pos, 10.0F - 19.627F, 20.0F, 30.0F, 0.01F);
}

TEST(carries_up_a_tilt)
{
    begin();
    carriers[0]->work->ang.x = 0x4000; /* -z is up */
    near = 1;
    dash_ring_carrier_step(carriers[0]);
    dash_ring_carrier_step(carriers[0]);
    CHECK_INT(history_asked, 1);
    CHECK_VEC(PLAYER(0)->pos, 10.0F, 20.0F + 19.627F, 30.0F, 0.01F);
}

/* a move of just LEAST_MOVE still carries */
TEST(the_least_move)
{
    Float z;

    begin();
    near = 1;
    dash_ring_carrier_step(carriers[0]);
    dash_ring_carrier_step(carriers[0]);
    z = carriers[0]->work->scl.y;
    CARRIER(carriers[0]->work)->phase = 0;
    carriers[0]->work->scl.y = z + LEAST_MOVE;
    dash_ring_carrier_step(carriers[0]);
    CHECK_INT(carriers[0]->work->mode, CARRIER_CARRY);
    CARRIER(carriers[0]->work)->phase = 0;
    carriers[0]->work->scl.y = z + (LEAST_MOVE * 0.99F);
    dash_ring_carrier_step(carriers[0]);
    CHECK_INT(carriers[0]->work->mode, CARRIER_WAIT);
}

/* a far carry ends at the quarter turn, still moving more than 3 a step */
TEST(a_quarter_turn_ends_it)
{
    begin();
    near = 1;
    dash_ring_carrier_step(carriers[0]);
    carriers[0]->work->scl.x = 1.0e6F;
    CARRIER(carriers[0]->work)->phase = 0x3e00;
    carriers[0]->work->scl.y = 0.0F;
    dash_ring_carrier_step(carriers[0]);
    CHECK_INT(carriers[0]->work->mode, CARRIER_CARRY);
    carriers[0]->work->scl.y = 0.0F;
    dash_ring_carrier_step(carriers[0]);
    CHECK_INT(carriers[0]->work->mode, CARRIER_WAIT);
}

/* the first step's move is a twentieth of the way, so a target within 61
 * ends the carry before it moves the player at all */
TEST(a_near_target_carries_no_one)
{
    begin();
    near = 1;
    carriers[0]->work->scl.x = 61.0F;
    dash_ring_carrier_step(carriers[0]);
    world_log[0] = 0;
    dash_ring_carrier_step(carriers[0]);
    CHECK_LOG("mode 0 %d;", PLAYER_MODE_RESET);
    CHECK_FLOAT(PLAYER(0)->pos.x, 5000.0F);
}

/* it's player 0 that flies on, whichever player was carried */
TEST(tails_flies_on)
{
    begin();
    character = CHARACTER_TAILS;
    present[1] = TRUE;
    near = 2;
    carriers[1]->work->scl.x = 10.0F;
    dash_ring_carrier_step(carriers[1]);
    world_log[0] = 0;
    dash_ring_carrier_step(carriers[1]);
    CHECK_LOG("mode 1 %d;mode 0 %d;", PLAYER_MODE_RESET, PLAYER_MODE_FLY);
}
