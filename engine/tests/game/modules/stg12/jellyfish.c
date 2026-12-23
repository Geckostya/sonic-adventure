/* modules/stg12/jellyfish.c: the jellyfish's tank, their drifting and
 * flight, and the port's pictures between two frames */
#include "check.h"

#include <math.h>
#include <ninja.h>

#include "stg12/jellyfish.c"

#define LEAVES_BY                                                              \
    (((VARS(BOX)->extent + 300.0F) * (VARS(BOX)->extent + 300.0F)) + 10.0F)
#define SWARM_STEP shelter_jellyfish_step
#define SWARM_ROOM (300 * sizeof(struct jellyfish))
#include "modules/swarm.h"

#define FISH(i) (&VARS(BOX)->jellyfish[i])

/* one jellyfish at the tank's center, still, and about to decide */
static struct jellyfish *one(void)
{
    struct jellyfish *fish;

    begin(1);
    fish = FISH(0);
    fish->pos.x = fish->pos.y = fish->pos.z = 0.0F;
    fish->timer = 0;
    fish->flags = 0;
    luck(0.5F, 0.5F, 0.5F, 0.5F, 0.5F);
    return fish;
}

static void send(struct jellyfish *fish, Float x, Float y, Float z)
{
    fish->speed.x = x;
    fish->speed.y = y;
    fish->speed.z = z;
}

/* ---- the tank ------------------------------------------------------------ */

TEST(a_tank_scatters_its_jellyfish)
{
    begin(3);
    CHECK_INT(allocated, 3 * (int)sizeof(struct jellyfish));
    CHECK_INT(VARS(BOX)->count, 3);
    CHECK_INT(VARS(BOX)->active, 0);
    luck(0.0F, 0.75F, 0.25F, 7.0F / 32768.0F, 0.9F);
    BOX->scl.y = 10.0F;
    shelter_jellyfish_scatter(&children[0].task);
    CHECK_FLOAT(FISH(0)->pos.x, -50.0F);
    CHECK_FLOAT(FISH(0)->pos.y, 5.0F);
    CHECK_FLOAT(FISH(0)->pos.z, -25.0F);
    CHECK_FLOAT(FISH(0)->speed.x, 0.0F);
    CHECK_FLOAT(FISH(0)->speed.y, 0.0F);
    CHECK_FLOAT(FISH(0)->speed.z, 0.0F);
    CHECK_INT(FISH(0)->flags, 2); /* 7 in 5 frames */
    CHECK_INT(FISH(0)->timer, 179);
    CHECK_INT(FISH(0)->pitch, 0);
    CHECK_INT(FISH(0)->target_pitch, 0);
    CHECK_INT(FISH(0)->yaw, 0);
    CHECK_INT(FISH(0)->target_yaw, 0);
    CHECK_INT(FISH(2)->timer, 100);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(freed, 1);
}

TEST(a_tanks_extent_is_its_longest_side)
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
        shelter_jellyfish_step(&children[0].task);
        CHECK_FLOAT(VARS(BOX)->extent, sides[i][3]);
    }
}

TEST(a_tank_holds_ang_zs_low_byte_and_one_in_the_editor)
{
    begin(0x1ff);
    CHECK_INT(VARS(BOX)->count, 0xff);
    editing = TRUE;
    shelter_jellyfish_step(&children[0].task);
    CHECK_INT(VARS(BOX)->count, 1);
}

TEST(a_tank_leaves)
{
    begin(1);
    leaves = TRUE;
    step_at(3);
    CHECK_INT(TASK_TIMER(BOX), 3);
    children[0].task.draw(&children[0].task);
    CHECK_INT(sprites, 0);
    children[0].task.step = shelter_jellyfish_step;
    STEP_CHILD(0);
    CHECK(children[0].task.step == shelter_jellyfish_step);
}

TEST(the_editor_shows_the_tank)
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

TEST(jellyfish_move_on_a_frames_first_step_in_view)
{
    struct jellyfish *fish = one();

    send(fish, 1.0F, 0.0F, 0.0F);
    viewed = FALSE;
    step_at(1);
    CHECK_NEAR(asked_radius, 102.603F, 1e-3F);
    viewed = TRUE;
    frame_step = 1;
    step_at(1);
    CHECK_INT(TASK_TIMER(BOX), 1);
    CHECK_FLOAT(fish->pos.x, 0.0F);
    frame_step = 0;
    step_at(1);
    CHECK_INT(TASK_TIMER(BOX), 2);
    CHECK_FLOAT(fish->pos.x, 1.0F);
    CHECK_INT(sprites, 1);
}

TEST(fewer_jellyfish_are_active_far_off)
{
    static const struct {
        Float off;
        int active;
    } cases[] = {{135.0F, 10}, {136.0F, 9}, {242.0F, 5},
                 {328.0F, 1},  {329.0F, 0}, {400.0F, 0}};
    int i;

    for (i = 0; i < 6; i++) {
        begin(10);
        camera.pos.z = BOX->pos.z + cases[i].off;
        step_at(1);
        CHECK_INT(VARS(BOX)->active, cases[i].active);
        CHECK_INT(sprites, cases[i].active);
        CHECK_INT(TASK_TIMER(BOX), 2);
    }
}

/* ---- the move ------------------------------------------------------------ */

TEST(a_jellyfish_drifts_and_slows)
{
    struct jellyfish *fish = one();

    send(fish, 1.0F, 2.0F, 3.0F);
    fish->timer = 5;
    step_at(16);
    CHECK_AT(fish->pos, 1.0F, 2.0F, 3.0F);
    CHECK_NEAR(fish->speed.x, 0.985F, 1e-6F);
    CHECK_NEAR(fish->speed.y, 1.8200091F, 1e-6F);
    CHECK_NEAR(fish->speed.z, 2.955F, 1e-6F);
    CHECK_INT(fish->timer, 4);
    CHECK_INT(roll, 0); /* its timer isn't out */
}

TEST(a_jellyfish_turns_back_at_the_walls)
{
    int axis, side;

    for (axis = 0; axis < 3; axis++) {
        for (side = -1; side <= 1; side += 2) {
            struct jellyfish *fish = one();
            Float keep = axis == 1 ? 0.91F : 0.985F;

            VECTOR_FLOATS(&fish->pos)[axis] = (Float)side * 49.0F;
            VECTOR_FLOATS(&fish->speed)[axis] = (Float)side * 0.5F;
            step_at(1);
            CHECK_FLOAT(VECTOR_FLOATS(&fish->pos)[axis], (Float)side * 49.5F);
            VECTOR_FLOATS(&fish->speed)[axis] = (Float)side * 0.5F;
            step_at(1); /* at the wall is past it */
            CHECK_FLOAT(VECTOR_FLOATS(&fish->pos)[axis], (Float)side * 49.5F);
            CHECK_NEAR(VECTOR_FLOATS(&fish->speed)[axis],
                       (Float)side * -0.5F * keep, 2e-5F);
        }
    }
}

/* ---- the decision -------------------------------------------------------- */

TEST(a_jellyfish_decides_every_16th_step_once_its_timer_is_out)
{
    static const struct {
        int at, timer;
        Bool decides;
    } cases[] = {{16, 0, TRUE},  {16, 1, TRUE},  {16, 2, FALSE},
                 {24, 0, FALSE}, {15, 0, FALSE}, {32, -5, TRUE}};
    int i;

    for (i = 0; i < 6; i++) {
        struct jellyfish *fish = one();

        hero.pos = BOX->pos;
        hero.pos.x += 29.0F;
        fish->timer = (Sint16)cases[i].timer;
        step_at(cases[i].at);
        CHECK_NEAR(fish->speed.x, cases[i].decides ? -0.3F : 0.0F, 1e-6F);
        CHECK_INT(fish->timer, cases[i].decides ? 50 : cases[i].timer > 1);
    }
}

TEST(each_ones_schedule_is_one_on_from_the_nexts)
{
    int i;

    begin(9);
    for (i = 0; i < 9; i++) {
        FISH(i)->pos.x = FISH(i)->pos.y = FISH(i)->pos.z = 0.0F;
        FISH(i)->timer = 0;
    }
    hero.pos = BOX->pos;
    hero.pos.y += 10.0F;
    step_at(10);
    for (i = 0; i < 9; i++) { /* 18 down to 10 */
        CHECK((FISH(i)->speed.y < -0.2F) == (i == 2));
    }
}

/* the tank's turn is left out of where player 0 stands */
TEST(a_jellyfish_in_a_turned_tank_flees_the_wrong_way)
{
    struct jellyfish *fish = one();

    BOX->ang.y = 0x4000;
    hero.pos = BOX->pos;
    hero.pos.x += 10.0F;
    step_at(16);
    CHECK_NEAR(fish->speed.x, -0.3F, 1e-3F);
    CHECK_NEAR(fish->speed.z, 0.0F, 1e-3F);
}

TEST(a_jellyfish_30_from_player_0_stays_calm)
{
    struct jellyfish *fish = one();

    hero.pos = BOX->pos;
    hero.pos.x += 30.0F;
    step_at(16);
    CHECK_INT(fish->timer, 100); /* it sets off its own way */
}

TEST(a_still_jellyfish_pushes_off_any_way)
{
    struct jellyfish *fish = one();

    send(fish, 0.005F, 0.0F, 0.0F); /* 0.0049 once it moves */
    luck(0.25F, 0.75F, 0.25F, 0.0F, 0.5F);
    step_at(16);
    CHECK_INT(fish->timer, 50);
    CHECK_NEAR(fish->speed.x, 0.154925F, 1e-4F);
    CHECK_NEAR(fish->speed.y, -0.15F, 1e-4F);
    CHECK_NEAR(fish->speed.z, -0.3F, 1e-4F);
    CHECK_INT(roll, 5);
    CHECK_INT(fish->flags, 0);
}

TEST(a_moving_jellyfish_keeps_its_course)
{
    struct jellyfish *fish = one();

    send(fish, 0.0052F, 0.0F, 0.0F); /* 0.0051 */
    fish->flags = 3;
    step_at(16);
    CHECK_NEAR(fish->speed.x, 0.005122F, 1e-6F);
    CHECK_INT(fish->timer, 0);
    CHECK_INT(fish->flags, 3 | JELLYFISH_FAR); /* the camera is 100 off */
    fish = one();
    camera.pos.z = BOX->pos.z + 80.0F;
    send(fish, 0.1F, 0.0F, 0.1F);
    step_at(16);
    CHECK_INT(fish->flags, 0);
}

TEST(one_decision_in_12_nudges_the_speed)
{
    struct jellyfish *fish = one();

    send(fish, 1.0F, 1.0F, 1.0F);
    luck(0.083F, 0.75F, 0.75F, 0.25F, 0.5F);
    step_at(16);
    CHECK_NEAR(fish->speed.x, 0.985F + 0.01F, 1e-4F);
    CHECK_NEAR(fish->speed.y, 0.91F + 0.005F, 1e-4F);
    CHECK_NEAR(fish->speed.z, 0.985F - 0.01F, 1e-4F);
    fish = one();
    send(fish, 1.0F, 1.0F, 1.0F);
    luck(0.084F, 0.75F, 0.75F, 0.25F, 0.5F);
    step_at(16);
    CHECK_NEAR(fish->speed.x, 0.985F, 1e-4F);
}

TEST(a_far_jellyfish_decides_an_eighth_as_often)
{
    static const struct {
        int at;
        Float camera;
        Bool decides, far;
    } cases[] = {{128, 100.0F, FALSE, TRUE}, {129, 100.0F, TRUE, TRUE},
                 {135, 100.0F, TRUE, TRUE},  {137, 100.0F, FALSE, TRUE},
                 {65, 100.0F, FALSE, TRUE},  {16, 79.0F, TRUE, FALSE},
                 {129, 79.0F, FALSE, FALSE}};
    int i;

    for (i = 0; i < 7; i++) {
        struct jellyfish *fish = one();

        fish->flags = JELLYFISH_FAR | 1;
        camera.pos.z = BOX->pos.z + cases[i].camera;
        hero.pos = BOX->pos;
        hero.pos.x += 10.0F;
        step_at(cases[i].at);
        CHECK_NEAR(fish->speed.x, cases[i].decides ? -0.3F : 0.0F, 1e-6F);
        CHECK_INT(fish->flags, cases[i].far ? JELLYFISH_FAR | 1 : 1);
    }
}

/* ---- the turn ------------------------------------------------------------ */

TEST(a_jellyfish_turns_a_twentieth_of_the_way_along_its_speed)
{
    static const struct {
        int at;
        Float x, y, z;
        int pitch, yaw;
    } cases[] = {{8, 0.0F, 1.0F, 1.0F, -7779, 0},
                 {8, 0.0F, -1.0F, -1.0F, 7779, 0x8000},
                 {8, 1.0F, 0.0F, 1.0F, 0, 0x2000},
                 {8, -1.0F, 0.0F, 1.0F, 0, -0x2000},
                 {8, 1.0F, 1.0F, 0.0F, 0x1000, 0x1800}, /* none along z */
                 {9, 1.0F, 0.0F, 1.0F, 0x1000, 0x1800}};
    int i;

    for (i = 0; i < 6; i++) {
        struct jellyfish *fish = one();

        send(fish, cases[i].x, cases[i].y, cases[i].z);
        fish->target_pitch = 0x1000;
        fish->target_yaw = 0x1800;
        step_at(cases[i].at);
        CHECK_NEAR(fish->target_pitch, cases[i].pitch, 2.0F);
        CHECK_NEAR((Sint16)(fish->target_yaw - cases[i].yaw), 0, 1.0F);
        CHECK_NEAR(fish->pitch, (Float)fish->target_pitch * 0.05F, 1.0F);
        CHECK_NEAR(fish->yaw, (Float)fish->target_yaw * 0.05F, 1.0F);
    }
}

TEST(a_turn_goes_the_short_way_and_stops_short)
{
    struct jellyfish *fish = one();

    fish->pitch = 0x7000;
    fish->target_pitch = -0x7000;
    fish->yaw = 1000;
    fish->target_yaw = 1019;
    step_at(1);
    CHECK_INT(fish->pitch, 0x7000 + 409);
    CHECK_INT(fish->yaw, 1000); /* a twentieth of 19 is nothing */
}

/* ---- the picture --------------------------------------------------------- */

TEST(jellyfish_draw_as_sprites_of_their_frames)
{
    struct jellyfish *fish = one();

    fish->pos.x = 5.0F;
    fish->pitch = 0x123;
    fish->flags = JELLYFISH_FAR | 4;
    BOX->ang.y = 0x4000;
    step_at(3);
    CHECK_INT(sprites, 1);
    CHECK_INT(last_image, 4);
    CHECK_INT(last_sprite.ang, 0x123);
    CHECK_FLOAT(last_sprite.sx, 1.0F);
    CHECK_FLOAT(last_sprite.sy, 1.0F);
    CHECK_PTR(last_sprite.tlist, &shelter_jellyfish_texlist);
    CHECK_PTR(last_sprite.tanim, shelter_jellyfish_frames);
    CHECK_AT(sprite_at, 1000.0F, 2000.0F, 2995.0F);
    CHECK_INT(blends[0], NJD_COLOR_BLENDING_SRCALPHA);
    CHECK_INT(blends[1], NJD_COLOR_BLENDING_ONE);
    frame_step = 1;
    children[0].task.draw(&children[0].task);
    frame_step = 0;
    viewed = FALSE;
    children[0].task.draw(&children[0].task);
    CHECK_INT(sprites, 1);
}

TEST(the_second_picture_draws_jellyfish_half_way)
{
    struct jellyfish *fish = one();

    send(fish, 2.0F, 4.0F, 6.0F);
    fish->pitch = 0x7000;
    fish->target_pitch = -0x7000;
    step_at(1);
    CHECK_AT(last_sprite.p, 0.0F, 0.0F, 0.0F);
    CHECK_INT(last_sprite.ang, 0x7000);
    frame_redrawing = TRUE;
    children[0].task.draw(&children[0].task);
    CHECK_AT(last_sprite.p, 1.0F, 2.0F, 3.0F);
    CHECK_INT(last_sprite.ang, 0x7000 + 204);
    now++; /* what the last frame found is no use */
    children[0].task.draw(&children[0].task);
    CHECK_AT(last_sprite.p, 2.0F, 4.0F, 6.0F);
}

TEST(the_found_store_has_room_for_2_tanks_and_36_jellyfish)
{
    static struct task tasks[3];

    now = 100;
    CHECK_PTR(shelter_jellyfish_claim(&tasks[0], 10), found_jellyfish);
    CHECK_PTR(shelter_jellyfish_claim(&tasks[1], 10), &found_jellyfish[10]);
    CHECK_PTR(shelter_jellyfish_claim(&tasks[2], 1), NULL);
    CHECK_PTR(shelter_jellyfish_found(&tasks[2]), NULL);
    CHECK_PTR(shelter_jellyfish_found(&tasks[1]), &found_tanks[1]);
    CHECK_PTR(shelter_jellyfish_claim(&tasks[1], 1), NULL); /* a stale slot */
    CHECK_PTR(shelter_jellyfish_found(&tasks[1]), NULL);
    now = 101;
    CHECK_PTR(shelter_jellyfish_found(&tasks[0]), NULL);
    CHECK_PTR(shelter_jellyfish_claim(&tasks[0], 37), NULL);
    CHECK_PTR(shelter_jellyfish_claim(&tasks[0], 36), found_jellyfish);
    CHECK_PTR(shelter_jellyfish_claim(&tasks[1], 1), NULL);
    CHECK_INT(shelter_jellyfish_found(&tasks[0])->count, 36);
}
