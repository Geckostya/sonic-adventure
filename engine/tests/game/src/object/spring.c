/* src/object/spring.c: springs, which throw a player along their y */
#include "check.h"

#include "object/spring.c"

#include "src/object/objects.h"

static Float ground_speed;
static Bool on_ground;
static NJS_VECTOR sent; /* the speed or angles a launch gave */
static Angle sent_ang[3];
static Sint16 sent_steps;

void player_bounce(Uint8 player, Float x, Float y, Float z)
{
    say("bounce %d;", player);
    place(&sent, x, y, z);
}

void player_launch(Uint8 player, const Angle *ang, Float speed, Sint16 steps)
{
    say("launch %d %g;", player, speed);
    memcpy(sent_ang, ang, sizeof sent_ang);
    sent_steps = steps;
}

Bool player_ground_speed(Uint8 player, Float *speed)
{
    if (on_ground) {
        *speed = ground_speed;
    }
    return on_ground;
}

Bool matrix_load_parent(void)
{
    njPopMatrix(1);
    njPushMatrix(NULL);
    return TRUE;
}

/* a spring that has run its first step, ready for a touch */
static void begin(void (*step)(struct task *task))
{
    world_begin();
    step(SELF);
    CHECK_INT(WORK->mode, SPRING_WAIT);
    CHECK_INT(draws, 0);
    WORK->tick = TOUCH_WAIT;
}

TEST(starts_at_rest_as_a_target)
{
    begin(spring_step);
    CHECK_INT(units[0].collision.kind, COLLISION_OBJECT);
    CHECK_INT(units[0].collision.count, 1);
    CHECK_INT(units[0].collision.flags, COLLISION_TARGET);
    CHECK_INT(units[0].shapes[0].flags, SHAPE_CYLINDER);
    CHECK_FLOAT(PHASE(WORK), 180.0F);
    CHECK_FLOAT(PHASE_SPEED(WORK), 0.0F);
    CHECK_PTR(SELF->draw, spring_draw);
    CHECK_PTR(SELF->destructor, spring_destroy);
    SELF->destructor(SELF);
    CHECK_LOG("%s", "");
}

TEST(does_nothing_once_it_leaves)
{
    world_begin();
    leaves = TRUE;
    spring_step(SELF);
    CHECK_INT(WORK->mode, SPRING_INIT);
    spring_b_step(SELF);
    CHECK_INT(WORK->mode, SPRING_INIT);
}

TEST(stays_still_untouched)
{
    int i;

    begin(spring_step);
    for (i = 0; i < 100; i++) {
        spring_step(SELF);
        CHECK_NEAR(VARS(WORK)->stretch, 0.0F, 1.0e-4F);
        CHECK_FLOAT(PHASE(WORK), 180.0F);
        CHECK_INT(registers, i + 1);
    }
    CHECK_INT(WORK->tick, TICK_LIMIT);
    CHECK_LOG("%s", "");
}

TEST(takes_a_touch_only_from_the_eleventh_step)
{
    int i;

    begin(spring_step);
    WORK->tick = 0;
    touch(&units[0].collision, &players[0].task);
    for (i = 0; i < 10; i++) {
        spring_step(SELF);
        CHECK_INT(WORK->mode, SPRING_WAIT);
        CHECK_INT(registers, 0);
    }
    spring_step(SELF);
    CHECK_INT(WORK->mode, SPRING_LAUNCH);
    CHECK_INT(WORK->submode, 0);
    CHECK_INT(registers, 0);
    CHECK_FLOAT(VARS(WORK)->stretch, LAUNCH_STRETCH);
    CHECK_FLOAT(PHASE(WORK), 270.0F);
    CHECK_FLOAT(PHASE_SPEED(WORK), 20.0F);
    CHECK_INT(units[0].collision.flags & COLLISION_HIT, 0);
}

TEST(a_touch_by_no_player_is_dropped)
{
    begin(spring_step);
    touch(&units[0].collision, SELF);
    spring_step(SELF);
    CHECK_INT(WORK->mode, SPRING_WAIT);
    CHECK_INT(registers, 1);
    CHECK_INT(units[0].collision.flags & COLLISION_HIT, 0);
}

TEST(player_1s_touch_throws_player_1)
{
    begin(spring_step);
    present[1] = TRUE;
    touch(&units[0].collision, &players[1].task);
    spring_step(SELF);
    CHECK_INT(WORK->submode, 1);
    spring_step(SELF);
    CHECK_LOG("sound %d;bounce 1;vibrate 1 4 15 0;", SE_SPRING);
    CHECK_INT(WORK->mode, SPRING_WAIT);
    CHECK_INT(WORK->tick, 0);
}

TEST(a_player_off_the_ground_counts_as_slow)
{
    begin(spring_step);
    WORK->mode = SPRING_LAUNCH;
    VARS(WORK)->stretch = LAUNCH_STRETCH;
    ground_speed = 9.0F;
    spring_step(SELF);
    CHECK_LOG("sound %d;bounce 0;vibrate 0 4 15 0;", SE_SPRING);
    CHECK_VEC(sent, 0.0F, 5.0F, 0.0F, 0.0F);
}

TEST(a_running_player_is_set_on_the_top)
{
    begin(spring_step);
    ADD_YSPD(WORK) = 2.0F;
    WORK->mode = SPRING_LAUNCH;
    VARS(WORK)->stretch = LAUNCH_STRETCH;
    on_ground = TRUE;
    ground_speed = RUN_SPEED;
    spring_step(SELF);
    CHECK_LOG("sound %d;mode 0 %d;mode 0 %d;bounce 0;vibrate 0 4 15 0;",
              SE_SPRING, PLAYER_MODE_STILL, PLAYER_MODE_RESET);
    CHECK_VEC(PLAYER(0)->pos, 10.0F, 27.0F, 30.0F, 0.0F);
    CHECK_VEC(sent, 0.0F, 7.0F, 0.0F, 0.0F);
}

TEST(a_slow_player_near_the_top_is_pulled_toward_it)
{
    begin(spring_step);
    WORK->mode = SPRING_LAUNCH;
    VARS(WORK)->stretch = LAUNCH_STRETCH;
    on_ground = TRUE;
    ground_speed = 0.9F;
    place(&PLAYER(0)->pos, 16.0F, 3.0F, 38.0F); /* 6 and 8 off: 10 */
    spring_step(SELF);
    CHECK_LOG("sound %d;mode 0 %d;mode 0 %d;bounce 0;vibrate 0 4 15 0;",
              SE_SPRING, PLAYER_MODE_STILL, PLAYER_MODE_RESET);
    CHECK_VEC(PLAYER(0)->pos, 14.8F, 3.0F, 36.4F, 1.0e-5F);
}

TEST(the_pull_starts_at_2_and_ends_at_14)
{
    static const struct {
        Float across;
        Bool pulled;
    } cases[] = {{1.9F, FALSE}, {2.0F, TRUE}, {13.9F, TRUE}, {14.0F, FALSE}};
    int i;

    begin(spring_step);
    for (i = 0; i < 4; i++) {
        WORK->mode = SPRING_LAUNCH;
        VARS(WORK)->stretch = LAUNCH_STRETCH;
        WORK->pos.x = 0.0F;
        place(&PLAYER(0)->pos, cases[i].across, 20.0F, 30.0F);
        world_log[0] = 0;
        spring_step(SELF);
        CHECK_INT(strstr(world_log, "mode") != NULL, cases[i].pulled);
        CHECK_NEAR(PLAYER(0)->pos.x,
                   cases[i].across - (cases[i].pulled ? PULL : 0.0F), 1.0e-5F);
    }
}

TEST(a_turned_spring_throws_along_its_y)
{
    begin(spring_step);
    WORK->ang.z = 0x4000; /* y to -x */
    WORK->mode = SPRING_LAUNCH;
    VARS(WORK)->stretch = LAUNCH_STRETCH;
    on_ground = TRUE;
    ground_speed = 2.0F;
    spring_step(SELF);
    CHECK_VEC(sent, -5.0F, 0.0F, 0.0F, 1.0e-4F);
    CHECK_VEC(PLAYER(0)->pos, 5.0F, 20.0F, 30.0F, 1.0e-4F);
}

/* turned about x, it throws along z, and stays the player's height */
TEST(a_spring_turned_along_z)
{
    begin(spring_step);
    WORK->ang.x = 0x4000; /* y to z */
    WORK->mode = SPRING_LAUNCH;
    VARS(WORK)->stretch = LAUNCH_STRETCH;
    on_ground = TRUE;
    ground_speed = 2.0F;
    spring_step(SELF);
    CHECK_VEC(sent, 0.0F, 0.0F, 5.0F, 1.0e-4F);
    CHECK_VEC(PLAYER(0)->pos, 10.0F, 20.0F, 35.0F, 1.0e-4F);
    CHECK_POPPED();
}

/* with no player to throw, it waits in SPRING_LAUNCH, sounding each step */
TEST(without_a_player_it_keeps_launching)
{
    begin(spring_step);
    WORK->mode = SPRING_LAUNCH;
    player_work[0] = NULL;
    spring_step(SELF);
    spring_step(SELF);
    CHECK_LOG("sound %d;sound %d;", SE_SPRING, SE_SPRING);
    CHECK_INT(WORK->mode, SPRING_LAUNCH);
}

/* after a launch, the coil bobs below its rest, and stops */
static void check_bob(void (*step)(struct task *task), Float *phase,
                      Float later_speed, int steps)
{
    Float least = 0.0F;
    int i;

    PHASE_SPEED(WORK) = 20.0F;
    *phase = 270.0F;
    step(SELF);
    CHECK_FLOAT(*phase, 290.0F);
    CHECK_FLOAT(PHASE_SPEED(WORK), later_speed);
    for (i = 1; *phase != 180.0F; i++) {
        CHECK(i < 100);
        step(SELF);
        CHECK(VARS(WORK)->stretch <= 0.0F);
        CHECK(VARS(WORK)->stretch >= -0.6F);
        if (VARS(WORK)->stretch < least) {
            least = VARS(WORK)->stretch;
        }
    }
    CHECK_INT(i, steps);
    CHECK_FLOAT(PHASE_SPEED(WORK), 0.0F);
    CHECK(least < -0.5F);
}

/* the bob slows only on the step that passes 290 */
static void check_bob_ends(void (*step)(struct task *task), Float *phase)
{
    PHASE_SPEED(WORK) = 20.0F;
    *phase = 290.0F;
    step(SELF);
    CHECK_FLOAT(*phase, 310.0F);
    CHECK_FLOAT(PHASE_SPEED(WORK), 20.0F);
    PHASE_SPEED(WORK) = 0.0F;
    *phase = 1080.0F; /* where the bob is 0, but not below */
    step(SELF);
    CHECK_FLOAT(*phase, njCos(0x4000) < 0.0F ? 180.0F : 1080.0F);
}

TEST(the_bob_at_its_ends)
{
    begin(spring_step);
    check_bob_ends(spring_step, &PHASE(WORK));
}

TEST(spring_bs_bob_at_its_ends)
{
    begin(spring_b_step);
    check_bob_ends(spring_b_step, &VARS(WORK)->phase_b);
}

TEST(the_bob_dies_away)
{
    begin(spring_step);
    /* 290 to past 1080 by 18 */
    check_bob(spring_step, &PHASE(WORK), 18.0F, 45);
}

TEST(spring_bs_bob_dies_away)
{
    begin(spring_b_step);
    /* 290 to past 1080 by 15 */
    check_bob(spring_b_step, &VARS(WORK)->phase_b, 15.0F, 54);
}

TEST(the_open_editor_stops_it)
{
    begin(spring_step);
    edit_mode = 1;
    editing = TRUE;
    PHASE_SPEED(WORK) = 20.0F;
    touch(&units[0].collision, &players[0].task);
    spring_step(SELF);
    CHECK_LOG("print %d <- ADD YSPD;", EDITOR_ROW_SCL_Y);
    CHECK_FLOAT(PHASE(WORK), 180.0F);
    CHECK_INT(registers, 0);
    CHECK_INT(WORK->tick, TOUCH_WAIT);
    CHECK_INT(draws, 3);
}

TEST(kills_its_placement)
{
    world_begin();
    WORK->mode = SPRING_KILL;
    spring_step(SELF);
    spring_b_step(SELF);
    CHECK_LOG("placement kill;placement kill;");
}

TEST(draws_the_top_on_the_coil)
{
    begin(spring_step);
    spring_coil_object.model = (NJS_MODEL *)&spring_coil_object;
    spring_coil_object.pos[1] = 1.0F;
    spring_coil_object.pos[2] = 3.0F;
    spring_top_object.model = (NJS_MODEL *)&spring_top_object;
    spring_top_object.pos[1] = 6.0F;
    spring_top_object.pos[2] = 5.0F;
    VARS(WORK)->stretch = 0.5F;
    spring_draw(SELF);
    CHECK_INT(draws, 3);
    CHECK_PTR(drawn[0].what, &spring_base_model);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_PTR(drawn[1].what, &spring_coil_object);
    CHECK_VEC(drawn[1].at, 10.0F, 21.0F, 33.0F, 0.0F);
    CHECK_VEC(drawn[1].y, 0.0F, 1.5F, 0.0F, 0.0F);
    CHECK_PTR(drawn[2].what, &spring_top_object);
    CHECK_VEC(drawn[2].at, 10.0F, 28.0F, 35.0F, 0.0F);
    CHECK_VEC(drawn[2].y, 0.0F, 1.0F, 0.0F, 0.0F);
    CHECK_POPPED();
}

TEST(spring_b_draws_its_top_from_its_coil)
{
    begin(spring_b_step);
    spring_b_coil_object.model = (NJS_MODEL *)&spring_b_coil_object;
    spring_b_coil_object.pos[1] = 1.0F;
    spring_b_coil_object.pos[2] = 3.0F;
    spring_b_top_object.model = (NJS_MODEL *)&spring_b_top_object;
    spring_b_top_object.pos[1] = 6.0F;
    spring_b_top_object.pos[2] = 5.0F;
    VARS(WORK)->stretch = 0.5F;
    WORK->ang.x = 0x4000; /* y to z */
    spring_b_draw(SELF);
    CHECK_INT(draws, 3);
    CHECK_PTR(drawn[0].what, &spring_b_base_model);
    CHECK_PTR(drawn[1].what, &spring_b_top_object);
    CHECK_VEC(drawn[1].at, 10.0F, 12.0F, 39.0F, 1.0e-4F);
    CHECK_PTR(drawn[2].what, &spring_b_coil_object);
    CHECK_VEC(drawn[2].at, 10.0F, 17.0F, 31.0F, 1.0e-4F);
    CHECK_VEC(drawn[2].y, 0.0F, 0.0F, 1.5F, 1.0e-4F);
    CHECK_POPPED();
}

TEST(spring_b_takes_a_touch_at_once)
{
    world_begin();
    spring_b_step(SELF);
    CHECK_INT(units[0].shapes[0].flags, SHAPE_SPHERE);
    CHECK_INT(units[0].collision.flags, COLLISION_TARGET);
    CHECK_INT(WORK->tick, TOUCH_WAIT);
    touch(&units[0].collision, &players[0].task);
    spring_b_step(SELF);
    CHECK_INT(WORK->mode, SPRING_LAUNCH);
    CHECK_FLOAT(VARS(WORK)->phase_b, 270.0F);
    NO_TIMER(WORK) = 40.0F;
    ADD_YSPD(WORK) = 1.5F;
    WORK->ang.x = 0x123;
    WORK->ang.y = 0x456;
    WORK->ang.z = 0x789;
    spring_b_step(SELF);
    CHECK_LOG("launch 0 6.5;vibrate 0 4 15 0;sound %d;", SE_SPRING);
    CHECK_INT(sent_ang[0], 0x123);
    CHECK_INT(sent_ang[1], 0x456);
    CHECK_INT(sent_ang[2], 0x789);
    CHECK_INT(sent_steps, 40);
    CHECK_INT(WORK->mode, SPRING_WAIT);
    CHECK_INT(WORK->tick, B_LAUNCH_TICK);
}

TEST(spring_b_drops_a_touch_by_no_player)
{
    begin(spring_b_step);
    touch(&units[0].collision, SELF);
    spring_b_step(SELF);
    CHECK_INT(WORK->mode, SPRING_WAIT);
    CHECK_INT(registers, 1);
    CHECK_INT(units[0].collision.flags & COLLISION_HIT, 0);
    WORK->tick = TOUCH_WAIT - 1; /* a step too soon for a touch */
    spring_b_step(SELF);
    CHECK_INT(registers, 1);
    WORK->tick = TICK_LIMIT;
    spring_b_step(SELF);
    CHECK_INT(WORK->tick, TICK_LIMIT);
    SELF->destructor(SELF);
}

/* far or slow, spring b sets the player at 0.8 of the way to its top */
TEST(spring_b_moves_a_slow_player)
{
    static const Float across[2] = {100.0F, 5.0F};
    int i;

    begin(spring_b_step);
    for (i = 0; i < 2; i++) {
        WORK->mode = SPRING_LAUNCH;
        VARS(WORK)->stretch = LAUNCH_STRETCH;
        NO_TIMER(WORK) = -3.0F;
        ADD_YSPD(WORK) = 5.0F;
        WORK->ang.x = 1;
        WORK->ang.y = 2;
        WORK->ang.z = 3;
        memset(sent_ang, 0, sizeof sent_ang);
        place(&PLAYER(0)->pos, 10.0F + across[i], 20.0F, 30.0F);
        spring_b_step(SELF);
        CHECK_VEC(PLAYER(0)->pos, 10.0F, 28.0F, 30.0F, 0.01F);
        CHECK(strstr(world_log, "launch 0 10;") != NULL);
        CHECK_INT(sent_ang[0], 1);
        CHECK_INT(sent_ang[1], 2);
        CHECK_INT(sent_ang[2], 3);
        CHECK_INT(sent_steps, 0);
        CHECK_FLOAT(NO_TIMER(WORK), 0.0F);
        CHECK_INT(strstr(world_log, "mode") != NULL, i);
        world_log[0] = 0;
    }
}

TEST(spring_b_sets_a_running_player_on_its_top)
{
    begin(spring_b_step);
    WORK->mode = SPRING_LAUNCH;
    VARS(WORK)->stretch = LAUNCH_STRETCH;
    NO_TIMER(WORK) = -3.0F;
    on_ground = TRUE;
    ground_speed = 4.0F;
    WORK->ang.x = 1;
    WORK->ang.y = 2;
    WORK->ang.z = 3;
    spring_b_step(SELF);
    CHECK_INT(sent_ang[0], 1);
    CHECK_INT(sent_ang[1], 2);
    CHECK_INT(sent_ang[2], 3);
    CHECK_VEC(PLAYER(0)->pos, 10.0F, 25.0F, 30.0F, 0.01F);
    CHECK_FLOAT(NO_TIMER(WORK), 0.0F);
    CHECK_LOG("mode 0 %d;mode 0 %d;launch 0 5;vibrate 0 4 15 0;sound %d;",
              PLAYER_MODE_STILL, PLAYER_MODE_RESET, SE_SPRING);
}

TEST(spring_b_labels_its_fields)
{
    begin(spring_b_step);
    edit_mode = 1;
    editing = TRUE;
    spring_b_step(SELF);
    CHECK_LOG("print %d <- NO TIMER;print %d <- ADD YSPD;", EDITOR_ROW_SCL_X,
              EDITOR_ROW_SCL_Y);
    CHECK_INT(registers, 0);
}
