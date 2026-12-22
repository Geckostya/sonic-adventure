/* src/object/spring_h.c: a spring board, which throws a player from its
 * front */
#include "check.h"

#include "object/common.h"
/* on the host a pointer moves the work's fields, so the test says whether
 * they lie in the same places */
static int same_place = 1;
#undef WORK_SAME_PLACE
#define WORK_SAME_PLACE(type, member) same_place

#include "object/spring_h.c"

#include "src/object/objects.h"

#define BOARD ((struct spring_h_work *)WORK)

static NJS_VECTOR sent;
static Angle sent_ang[3];

void player_launch_speed(Uint8 player, NJS_VECTOR *speed, const Angle *ang,
                         Sint16 steps)
{
    say("launch %d %d;", player, steps);
    sent = *speed;
    memcpy(sent_ang, ang, sizeof sent_ang);
}

static void begin(Float x_scale)
{
    world_begin();
    collision_place = offsetof(struct spring_h_work, collision);
    memset(&units[0].body, 0, sizeof units[0].body);
    place(&BOARD->pos, 10.0F, 20.0F, 30.0F);
    BOARD->x_scale = x_scale;
    spring_h_start(SELF);
}

static void touch_side(int player)
{
    touch(BOARD->collision, &players[player].task);
    BOARD->collision->flags |= COLLISION_HIT_SIDE;
}

TEST(wont_start_with_its_fields_elsewhere)
{
    same_place = 0;
    begin(1.0F);
    CHECK_PTR(SELF->step, NULL);
    CHECK_PTR(BOARD->collision, NULL);
}

TEST(starts_as_long_as_its_scale)
{
    begin(2.0F);
    CHECK_PTR(SELF->step, spring_h_step);
    CHECK_PTR(SELF->draw, spring_h_draw);
    CHECK_INT(BOARD->collision->flags, COLLISION_TARGET);
    CHECK_FLOAT(BOARD->collision->shapes->size_y, 40.0F);
    CHECK_FLOAT(BOARD->collision->radius, 56.0F);
    SELF->destructor(SELF);
}

TEST(keeps_its_shape_without_a_scale)
{
    begin(0.0F);
    CHECK_FLOAT(BOARD->collision->shapes->size_y, BOARD_LENGTH);
    CHECK_FLOAT(BOARD->collision->radius, 0.0F);
    spring_h_step(SELF);
    CHECK_VEC(drawn[0].x, 1.0F, 0.0F, 0.0F, 0.0F);
}

TEST(does_nothing_once_it_leaves)
{
    begin(1.0F);
    leaves = TRUE;
    spring_h_step(SELF);
    CHECK_INT(draws, 0);
    CHECK_INT(registers, 0);
}

TEST(throws_a_player_from_its_front)
{
    begin(1.0F);
    BOARD->add_yspd = 1.5F;
    BOARD->ang.x = 0x100;
    BOARD->ang.z = 0x300;
    place(&PLAYER(0)->pos, 17.0F, 22.0F, 28.0F);
    touch_side(0);
    spring_h_step(SELF);
    CHECK_LOG("place 0;launch 0 30;sound %d;", SE_SPRING);
    CHECK_VEC(PLAYER(0)->pos, 17.0F, 22.0F, 38.0F, 1.0e-4F);
    CHECK_VEC(sent, 0.0F, 6.5F, 0.0F, 0.0F);
    CHECK_INT(sent_ang[0], 0x100);
    CHECK_INT(sent_ang[1], 0x8000);
    CHECK_INT(sent_ang[2], 0x300);
    CHECK_INT(BOARD->collision->flags & COLLISION_TARGET, 0);
    CHECK_INT(BOARD->mode, SPRING_H_SWING);
    CHECK_INT(BOARD->timer, SWING_STEPS - 1);
    CHECK_INT(BOARD->sound_wait, SOUND_STEPS - 1);
    CHECK_INT(registers, 1);
}

/* turned a quarter, its front is x and its length runs along z */
TEST(a_turned_board_throws_from_its_own_front)
{
    begin(1.0F);
    BOARD->ang.y = 0x4000;
    place(&PLAYER(0)->pos, 9.0F, 22.0F, 25.0F);
    touch_side(0);
    spring_h_step(SELF);
    CHECK_VEC(PLAYER(0)->pos, 18.0F, 22.0F, 25.0F, 1.0e-4F);
    CHECK_INT((Uint16)sent_ang[1], 0xc000);
}

TEST(throws_player_1_too)
{
    begin(1.0F);
    present[1] = TRUE;
    touch_side(1);
    spring_h_step(SELF);
    CHECK_LOG("place 1;launch 1 30;sound %d;", SE_SPRING);
}

TEST(only_a_players_touch_at_the_side_counts)
{
    begin(1.0F);
    touch(BOARD->collision, &players[0].task); /* not the side */
    spring_h_step(SELF);
    touch_side(0);
    toucher.kind = COLLISION_ENEMY;
    spring_h_step(SELF);
    BOARD->collision->flags = COLLISION_TARGET | COLLISION_HIT_SIDE;
    spring_h_step(SELF);
    CHECK_LOG("%s", "");
    CHECK_INT(BOARD->mode, SPRING_H_WAIT);
    CHECK(BOARD->collision->flags & COLLISION_TARGET);
}

/* a touch by a task that's no player drops the target but throws none, and
 * the board never swings to make it a target again */
TEST(a_stranger_leaves_it_no_target)
{
    begin(1.0F);
    touch(BOARD->collision, SELF);
    BOARD->collision->flags |= COLLISION_HIT_SIDE;
    spring_h_step(SELF);
    BOARD->collision->flags &= ~(COLLISION_HIT | COLLISION_HIT_SIDE);
    spring_h_step(SELF);
    CHECK_INT(BOARD->mode, SPRING_H_WAIT);
    CHECK_INT(BOARD->collision->flags & COLLISION_TARGET, 0);
}

TEST(throws_each_step_but_sounds_every_tenth)
{
    int i;
    int sounds = 0;

    begin(1.0F);
    touch_side(0);
    for (i = 0; i < 21; i++) {
        world_log[0] = 0;
        spring_h_step(SELF);
        CHECK(strstr(world_log, "launch") != NULL);
        if (strstr(world_log, "sound") != NULL) {
            CHECK_INT(i % 10, 0);
            sounds++;
        }
        CHECK_INT(BOARD->timer, SWING_STEPS - 1);
    }
    CHECK_INT(sounds, 3);
}

TEST(swings_less_and_less_then_stops)
{
    Float first = 0.0F;
    Float last = 0.0F;
    int i;

    begin(1.0F);
    touch_side(0);
    spring_h_step(SELF);
    /* 12 degrees in: sin is 0.2079 */
    CHECK_NEAR(BOARD->lift, -2.975F * 0.2079F, 1.0e-3F);
    BOARD->collision->flags = 0;
    for (i = 1; i < SWING_STEPS; i++) {
        spring_h_step(SELF);
        CHECK_INT(BOARD->mode, SPRING_H_SWING);
        if (i < 30 && BOARD->lift > first) {
            first = BOARD->lift;
        }
        if (i >= 90 && BOARD->lift > last) {
            last = BOARD->lift;
        }
    }
    CHECK(last > 0.0F);
    CHECK(last < first / 3.0F);
    spring_h_step(SELF);
    CHECK_INT(BOARD->mode, SPRING_H_WAIT);
    CHECK_FLOAT(BOARD->lift, 0.0F);
    CHECK_INT(BOARD->collision->flags, COLLISION_TARGET);
    CHECK_INT(BOARD->sound_wait, 0);
}

TEST(draws_the_board_out_along_its_slant)
{
    begin(3.0F);
    BOARD->mode = SPRING_H_SWING;
    BOARD->lift = 10.0F;
    spring_h_draw(SELF);
    CHECK_PTR(drawn[0].what, &spring_h_base_model);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_VEC(drawn[0].x, 3.0F, 0.0F, 0.0F, 0.0F);
    CHECK_PTR(drawn[1].what, &spring_h_board_model);
    CHECK_VEC(drawn[1].at, 10.0F, 28.03207F, 35.95699F, 1.0e-4F);
    BOARD->mode = SPRING_H_WAIT;
    BOARD->ang.y = 0x4000;
    spring_h_draw(SELF);
    CHECK_VEC(drawn[3].at, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_VEC(drawn[3].x, 0.0F, 0.0F, -3.0F, 1.0e-4F);
    CHECK_POPPED();
}

TEST(the_editor_resizes_it)
{
    begin(1.0F);
    editing = TRUE;
    BOARD->x_scale = 4.0F;
    spring_h_step(SELF);
    CHECK_LOG("print %d <- X SCALE;print %d <- ADD YSPD;", EDITOR_ROW_SCL_X,
              EDITOR_ROW_SCL_Y);
    CHECK_FLOAT(BOARD->collision->shapes->size_y, 80.0F);
    CHECK_FLOAT(BOARD->collision->radius, 96.0F);
}
