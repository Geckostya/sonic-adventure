/* modules/stg09/flies.c: the flies' box, their wandering and flight, and the
 * port's pictures between two frames */
#include "check.h"

#include <ninja.h>

#include "stg09/flies.c"

#define LEAVES_BY 62510.0F
#define SWARM_STEP flies_step
#define SWARM_ROOM (300 * sizeof(struct fly))
#include "modules/swarm.h"

#define FLY(i) (&VARS(BOX)->flies[i])

/* one fly at the box's center, still, and about to decide */
static struct fly *one(void)
{
    struct fly *fly;

    begin(1);
    fly = FLY(0);
    fly->pos.x = fly->pos.y = fly->pos.z = 0.0F;
    fly->timer = 0;
    luck(0.5F, 0.5F, 0.5F, 0.5F, 0.5F);
    return fly;
}

static void send(struct fly *fly, Float x, Float y, Float z)
{
    fly->speed.x = x;
    fly->speed.y = y;
    fly->speed.z = z;
}

/* ---- the box ------------------------------------------------------------- */

TEST(a_box_scatters_its_flies)
{
    int i;

    begin(3);
    CHECK_INT(allocated, 3 * (int)sizeof(struct fly));
    CHECK_INT(VARS(BOX)->count, 3);
    CHECK_INT(VARS(BOX)->active, 0);
    CHECK_FLOAT(VARS(BOX)->extent, 50.0F);
    luck(0.0F, 0.75F, 0.25F, 0.9F, 0.5F);
    BOX->scl.y = 10.0F;
    flies_scatter(&children[0].task);
    CHECK_FLOAT(FLY(0)->pos.x, -50.0F);
    CHECK_FLOAT(FLY(0)->pos.y, 5.0F);
    CHECK_FLOAT(FLY(0)->pos.z, -25.0F);
    CHECK_INT(FLY(0)->timer, 35);
    for (i = 0; i < 3; i++) {
        CHECK_FLOAT(FLY(i)->speed.x, 0.0F);
        CHECK_FLOAT(FLY(i)->speed.y, 0.0F);
        CHECK_FLOAT(FLY(i)->speed.z, 0.0F);
        CHECK_INT(FLY(i)->flags, 0);
        CHECK_INT(FLY(i)->heading, 0);
        CHECK_INT(FLY(i)->target_heading, 0);
    }
    CHECK_FLOAT(FLY(2)->pos.y, 0.0F);
    CHECK_INT(FLY(2)->timer, 20);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(freed, 1);
}

TEST(a_boxs_extent_is_its_longest_side)
{
    static const Float sides[4][4] = {{3.0F, 2.0F, 1.0F, 3.0F},
                                      {1.0F, 3.0F, 2.0F, 3.0F},
                                      {1.0F, 2.0F, 3.0F, 3.0F},
                                      {3.0F, 4.0F, 5.0F, 5.0F}};
    int i;

    for (i = 0; i < 4; i++) {
        begin(1);
        BOX->scl.x = sides[i][0];
        BOX->scl.y = sides[i][1];
        BOX->scl.z = sides[i][2];
        flies_step(&children[0].task);
        CHECK_FLOAT(VARS(BOX)->extent, sides[i][3]);
    }
}

TEST(a_box_holds_ang_zs_low_byte_and_one_in_the_editor)
{
    begin(0x1ff);
    CHECK_INT(VARS(BOX)->count, 0xff);
    editing = TRUE;
    flies_step(&children[0].task);
    CHECK_INT(VARS(BOX)->count, 1);
}

TEST(a_box_leaves)
{
    begin(1);
    leaves = TRUE;
    step_at(3);
    CHECK_INT(TASK_TIMER(BOX), 3);
    children[0].task.draw(&children[0].task);
    CHECK_INT(sprites, 0);
    children[0].task.step = flies_step;
    STEP_CHILD(0);
    CHECK(children[0].task.step == flies_step);
}

TEST(the_editor_shows_the_box)
{
    begin(0x107);
    editing = TRUE;
    BOX->ang.y = 0x4000;
    step_at(3);
    CHECK_INT(texts, 4);
    CHECK_INT(numbers, 1);
    CHECK_INT(last_number, 7);
    CHECK_INT(cubes, 1);
    CHECK_AT(cube_at, 1000.0F, 2000.0F, 3000.0F);
    CHECK_AT(cube_side, 1000.0F, 2000.0F, 2990.0F); /* a fifth of 50 */
    CHECK_INT(TASK_TIMER(BOX), 3);
    CHECK_INT(sprites, 0);
}

TEST(flies_move_on_a_frames_first_step_in_view)
{
    struct fly *fly = one();

    send(fly, 1.0F, 0.0F, 0.0F);
    viewed = FALSE;
    step_at(1);
    CHECK_NEAR(asked_radius, 102.603F, 1e-3F);
    viewed = TRUE;
    frame_step = 1;
    step_at(1);
    CHECK_INT(TASK_TIMER(BOX), 1);
    CHECK_FLOAT(fly->pos.x, 0.0F);
    frame_step = 0;
    step_at(1);
    CHECK_INT(TASK_TIMER(BOX), 2);
    CHECK_FLOAT(fly->pos.x, 1.0F);
    CHECK_INT(sprites, 1);
}

TEST(fewer_flies_are_active_far_off)
{
    static const struct {
        Float off;
        int active;
    } cases[] = {{150.0F, 10},
                 {151.0F, 9},
                 {80050.0F, 5},
                 {160045.0F, 0},
                 {170000.0F, 0}}; /* at 400 squared, not 400 */
    int i;

    for (i = 0; i < 5; i++) {
        begin(10);
        camera.pos.z = BOX->pos.z + cases[i].off;
        step_at(1);
        CHECK_INT(VARS(BOX)->active, cases[i].active);
        CHECK_INT(sprites, cases[i].active);
        CHECK_INT(TASK_TIMER(BOX), 2);
    }
}

/* ---- the move ------------------------------------------------------------ */

TEST(a_fly_moves_and_slows)
{
    struct fly *fly = one();

    send(fly, 1.0F, 2.0F, 3.0F);
    fly->timer = 5;
    step_at(8);
    CHECK_AT(fly->pos, 1.0F, 2.0F, 3.0F);
    CHECK_NEAR(fly->speed.x, 0.98F, 1e-6F);
    CHECK_NEAR(fly->speed.y, 1.8800094F, 1e-6F);
    CHECK_NEAR(fly->speed.z, 2.94F, 1e-6F);
    CHECK_INT(fly->timer, 4);
    CHECK_INT(roll, 0); /* its timer isn't out */
}

TEST(a_fly_turns_back_at_the_walls)
{
    int axis, side;

    for (axis = 0; axis < 3; axis++) {
        for (side = -1; side <= 1; side += 2) {
            struct fly *fly = one();
            Float keep = axis == 1 ? 0.94F : 0.98F;

            VECTOR_FLOATS(&fly->pos)[axis] = (Float)side * 49.0F;
            VECTOR_FLOATS(&fly->speed)[axis] = (Float)side * 0.5F;
            step_at(1);
            CHECK_FLOAT(VECTOR_FLOATS(&fly->pos)[axis], (Float)side * 49.5F);
            VECTOR_FLOATS(&fly->speed)[axis] = (Float)side * 0.5F;
            step_at(1); /* at the wall is past it */
            CHECK_FLOAT(VECTOR_FLOATS(&fly->pos)[axis], (Float)side * 49.5F);
            CHECK_NEAR(VECTOR_FLOATS(&fly->speed)[axis],
                       (Float)side * -0.5F * keep, 2e-5F);
        }
    }
}

/* ---- the decision -------------------------------------------------------- */

TEST(a_fly_decides_every_eighth_step_once_its_timer_is_out)
{
    static const struct {
        int at, timer;
        Bool decides;
    } cases[] = {{8, 0, TRUE},   {8, 1, TRUE},  {8, 2, FALSE},
                 {12, 0, FALSE}, {7, 0, FALSE}, {16, -5, TRUE}};
    int i;

    for (i = 0; i < 6; i++) {
        struct fly *fly = one();

        hero.pos = BOX->pos;
        hero.pos.x += 10.0F;
        fly->timer = (Sint16)cases[i].timer;
        step_at(cases[i].at);
        CHECK_FLOAT(fly->speed.x, cases[i].decides ? -1.0F : 0.0F);
        CHECK_INT(fly->timer, cases[i].decides ? 10 : cases[i].timer > 1);
    }
}

TEST(each_flys_schedule_is_one_on_from_the_nexts)
{
    int i;

    begin(9);
    for (i = 0; i < 9; i++) {
        FLY(i)->pos.x = FLY(i)->pos.y = FLY(i)->pos.z = 0.0F;
        FLY(i)->timer = 0;
    }
    hero.pos = BOX->pos;
    hero.pos.y += 10.0F;
    step_at(6);
    for (i = 0; i < 9; i++) { /* 14 down to 6 */
        CHECK((FLY(i)->speed.y < -0.9F) == (i == 6));
    }
}

TEST(a_fly_flees_player_0_or_else_the_camera)
{
    static const struct {
        Float player, camera, x, z;
    } cases[] = {{19.0F, 500.0F, -1.0F, 0.0F},
                 {19.0F, 30.0F, -1.0F, 0.0F},
                 {20.0F, 39.0F, 0.0F, -1.0F},
                 {20.0F, 41.0F, 0.0F, 0.0F}};
    int i;

    for (i = 0; i < 4; i++) {
        struct fly *fly = one();

        send(fly, 0.0F, 5.0F, 0.0F); /* so that it won't wander */
        hero.pos = camera.pos = BOX->pos;
        hero.pos.x += cases[i].player;
        hero.pos.y += 5.0F;
        camera.pos.y += 5.0F;
        camera.pos.z += cases[i].camera;
        VARS(BOX)->extent = 1000.0F;
        step_at(8);
        CHECK_NEAR(fly->speed.x, cases[i].x, 1e-3F);
        CHECK_NEAR(fly->speed.z, cases[i].z, 1e-3F);
        CHECK_NEAR(fly->speed.y, i == 3 ? 4.7F : 0.0F, 1e-3F);
        CHECK_INT(fly->timer, i == 3 ? 0 : 10);
    }
}

/* the box's turn is left out of where player 0 stands */
TEST(a_fly_in_a_turned_box_flees_the_wrong_way)
{
    struct fly *fly = one();

    BOX->ang.y = 0x4000;
    hero.pos = BOX->pos;
    hero.pos.x += 10.0F;
    step_at(8);
    CHECK_NEAR(fly->speed.x, -1.0F, 1e-3F);
    CHECK_NEAR(fly->speed.z, 0.0F, 1e-3F);
}

TEST(a_slow_fly_at_the_center_wanders_any_way)
{
    struct fly *fly = one();

    luck(0.5F, 0.75F, 0.25F, 1.0F - (1.0F / 32768.0F), 0.5F);
    step_at(8);
    CHECK_INT(fly->timer, 20);
    CHECK_NEAR(fly->speed.x, 0.5F, 1e-4F);
    CHECK_NEAR(fly->speed.y, -0.5F, 1e-4F);
    CHECK_NEAR(fly->speed.z, 1.0F, 1e-3F);
    CHECK_INT(roll, 5);
}

TEST(a_slow_fly_off_the_center_goes_outward_four_times_in_five)
{
    struct fly *fly = one();

    fly->pos.x = 3.0F;
    fly->pos.z = -4.0F;
    luck(0.25F, 0.79F, 0.5F, 0.5F, 0.25F);
    step_at(8);
    CHECK_INT(fly->timer, 10);
    CHECK_NEAR(fly->speed.x, 0.3F, 1e-4F);
    CHECK_NEAR(fly->speed.y, 0.0F, 1e-4F);
    CHECK_NEAR(fly->speed.z, -0.2F, 1e-4F);
    fly = one();
    fly->pos.x = 3.0F;
    fly->pos.z = -4.0F;
    luck(0.25F, 0.81F, 0.75F, 0.5F, 0.75F);
    step_at(8);
    CHECK_NEAR(fly->speed.x, 0.5F, 1e-4F);
    CHECK_NEAR(fly->speed.z, 0.5F, 1e-4F);
}

TEST(a_fly_faster_than_a_fifth_keeps_its_course)
{
    struct fly *fly = one();

    send(fly, 0.21F, 0.0F, 0.0F); /* 0.2058 once it moves */
    step_at(8);
    CHECK_NEAR(fly->speed.x, 0.2058F, 1e-4F);
    CHECK_INT(fly->timer, 0);
    CHECK_INT(fly->flags, FLY_FAR); /* the camera is 100 off */
    fly = one();
    camera.pos.z = BOX->pos.z + 84.0F;
    send(fly, 0.21F, 0.0F, 0.0F);
    step_at(8);
    CHECK_INT(fly->flags, 0);
    fly = one();
    send(fly, 0.204F, 0.0F, 0.0F); /* 0.1999 */
    step_at(8);
    CHECK_INT(fly->timer, 20);
}

TEST(one_decision_in_13_nudges_the_speed)
{
    struct fly *fly = one();

    send(fly, 1.0F, 1.0F, 1.0F);
    luck(0.076F, 0.75F, 0.75F, 0.25F, 0.5F);
    step_at(8);
    CHECK_NEAR(fly->speed.x, 0.98F + 0.04F, 1e-4F);
    CHECK_NEAR(fly->speed.y, 0.94F + 0.02F, 1e-4F);
    CHECK_NEAR(fly->speed.z, 0.98F - 0.04F, 1e-4F);
    fly = one();
    send(fly, 1.0F, 1.0F, 1.0F);
    luck(0.078F, 0.75F, 0.75F, 0.25F, 0.5F);
    step_at(8);
    CHECK_NEAR(fly->speed.x, 0.98F, 1e-4F);
}

TEST(a_far_fly_decides_an_eighth_as_often)
{
    static const struct {
        int at;
        Float camera;
        Bool decides, far;
    } cases[] = {{64, 100.0F, FALSE, TRUE}, {65, 100.0F, TRUE, TRUE},
                 {71, 100.0F, TRUE, TRUE},  {73, 100.0F, FALSE, TRUE},
                 {8, 84.0F, TRUE, FALSE},   {65, 84.0F, FALSE, FALSE}};
    int i;

    for (i = 0; i < 6; i++) {
        struct fly *fly = one();

        fly->flags = FLY_FAR;
        camera.pos.z = BOX->pos.z + cases[i].camera;
        hero.pos = BOX->pos;
        hero.pos.x += 10.0F;
        step_at(cases[i].at);
        CHECK_FLOAT(fly->speed.x, cases[i].decides ? -1.0F : 0.0F);
        CHECK_INT(fly->flags, cases[i].far ? FLY_FAR : 0);
    }
}

/* ---- the heading --------------------------------------------------------- */

TEST(a_fly_turns_half_way_along_its_speed)
{
    static const struct {
        int at, camera;
        Float x, y, z;
        int target;
    } cases[] = {{4, 0, 1.0F, 0.0F, 0.0F, 0x4000},
                 {4, 0, 0.0F, 1.0F, 0.0F, -0x8000},
                 {4, 0, 0.0F, -1.0F, 0.0F, 0},
                 {4, 0x4000, 0.0F, 0.0F, 1.0F, 0x4000},
                 {4, 0x8000, 1.0F, 0.0F, 0.0F, -0x4000},
                 {5, 0, 1.0F, 0.0F, 0.0F, 0x1000}};
    int i;

    for (i = 0; i < 6; i++) {
        struct fly *fly = one();

        send(fly, cases[i].x, cases[i].y, cases[i].z);
        fly->target_heading = 0x1000;
        camera.ang.y = cases[i].camera;
        step_at(cases[i].at);
        CHECK_NEAR((Sint16)(fly->target_heading - cases[i].target), 0, 1.0F);
        CHECK_NEAR(fly->heading, fly->target_heading / 2, 1.0F);
    }
}

TEST(a_heading_turns_the_short_way_round)
{
    struct fly *fly = one();

    fly->heading = 0x7000;
    fly->target_heading = -0x7000;
    step_at(1);
    CHECK_INT(fly->heading, -0x8000);
    step_at(4); /* the lift alone turns a still fly up */
    CHECK_INT(fly->target_heading, -0x8000);
}

/* ---- the picture --------------------------------------------------------- */

TEST(flies_draw_as_two_sprites_in_turn)
{
    struct fly *fly = one();

    fly->pos.x = 5.0F;
    fly->heading = 0x123;
    BOX->ang.y = 0x4000;
    step_at(3);
    CHECK_INT(sprites, 1);
    CHECK_INT(last_image, 1);
    CHECK_INT(last_sprite.ang, 0x123);
    CHECK_FLOAT(last_sprite.sx, 0.2F);
    CHECK_FLOAT(last_sprite.sy, 0.2F);
    CHECK_PTR(last_sprite.tlist, &obj_casino9_texlist);
    CHECK_PTR(last_sprite.tanim, flies_frames);
    CHECK_AT(sprite_at, 1000.0F, 2000.0F, 2995.0F);
    CHECK_INT(blends[0], NJD_COLOR_BLENDING_SRCALPHA);
    CHECK_INT(blends[1], NJD_COLOR_BLENDING_INVSRCALPHA);
    step_at(4);
    CHECK_INT(last_image, 0);
    frame_step = 1;
    children[0].task.draw(&children[0].task);
    frame_step = 0;
    viewed = FALSE;
    children[0].task.draw(&children[0].task);
    CHECK_INT(sprites, 2);
}

TEST(the_second_picture_draws_flies_half_way)
{
    struct fly *fly = one();

    send(fly, 2.0F, 4.0F, 6.0F);
    fly->heading = 0x7000;
    fly->target_heading = -0x7000;
    step_at(1);
    CHECK_AT(last_sprite.p, 0.0F, 0.0F, 0.0F);
    CHECK_INT(last_sprite.ang, 0x7000);
    frame_redrawing = TRUE;
    children[0].task.draw(&children[0].task);
    CHECK_AT(last_sprite.p, 1.0F, 2.0F, 3.0F);
    CHECK_INT(last_sprite.ang, 0x7800);
    now++; /* what the last frame found is no use */
    children[0].task.draw(&children[0].task);
    CHECK_AT(last_sprite.p, 2.0F, 4.0F, 6.0F);
}

TEST(the_found_store_has_room_for_12_boxes_and_1420_flies)
{
    static struct task tasks[13];
    int i;

    now = 100;
    for (i = 0; i < 12; i++) {
        CHECK_PTR(flies_claim(&tasks[i], 10), &found_flies[10 * i]);
    }
    CHECK_PTR(flies_claim(&tasks[12], 1), NULL);
    CHECK_PTR(flies_found(&tasks[12]), NULL);
    CHECK_PTR(flies_found(&tasks[3]), &found_boxes[3]);
    CHECK_PTR(flies_claim(&tasks[3], 1), NULL); /* its slot is stale now */
    CHECK_PTR(flies_found(&tasks[3]), NULL);
    now = 101;
    CHECK_PTR(flies_found(&tasks[4]), NULL);
    CHECK_PTR(flies_claim(&tasks[0], 1421), NULL);
    CHECK_PTR(flies_claim(&tasks[0], 1420), found_flies);
    CHECK_PTR(flies_claim(&tasks[1], 1), NULL);
    CHECK_INT(flies_found(&tasks[0])->count, 1420);
}
