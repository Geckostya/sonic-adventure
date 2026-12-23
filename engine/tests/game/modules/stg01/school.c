/* modules/stg01/school.c: the school's scatter and share, how a fish swims,
 * flees and turns, its draw, and the store the port draws halfway by */
#include "check.h"

#include "stg01/school.c"

#define LEAVES_BY leave_range
#define SWARM_STEP beach_school_step
#define SWARM_ROOM 16384
static Float leave_range = 202510.0F; /* 450 squared and 10 */
#include "modules/swarm.h"

#define TASK (&children[0].task)
#define FISH(i) (&VARS(BOX)->fish[i])

static NJS_MODEL fish_models[3];
static int draws, drawn_kind[256];
static NJS_POINT3 drawn_at[256], drawn_ahead[256];

Bool texture_set_stage(void)
{
    return TRUE;
}

Bool matrix_load_parent(void)
{
    njPopMatrix(1);
    njPushMatrix(NULL);
    return TRUE;
}

void draw_model(NJS_MODEL *model)
{
    drawn_kind[draws] = (int)(model - fish_models) + 1;
    drawn_at[draws] = placed(0.0F, 0.0F, 0.0F);
    drawn_ahead[draws] = placed(0.0F, 0.0F, 1.0F);
    draws++;
}

static void run(int count)
{
    while (count-- > 0) {
        draws = 0;
        STEP_CHILD(0);
    }
}

/* a school of count, whose fish stay at the center for a while */
static void begin_school(int count)
{
    int i;

    begin(count);
    beach_school_fish_1_object.model = &fish_models[0];
    beach_school_fish_2_object.model = &fish_models[1];
    beach_school_fish_3_object.model = &fish_models[2];
    for (i = 0; i < count; i++) {
        FISH(i)->timer = 1000;
    }
    draws = 0;
}

/* one fish that decides its course on its next step, from still */
static struct school_fish *decider(void)
{
    begin_school(1);
    FISH(0)->timer = 1;
    return FISH(0);
}

/* ---- its start ----------------------------------------------------------- */

TEST(the_school_starts_with_its_count)
{
    begin(300); /* the low byte alone */
    CHECK(TASK->step == beach_school_run);
    CHECK_INT(VARS(BOX)->count, 44);
    CHECK_INT(VARS(BOX)->active, 0);
    CHECK_INT(allocated, 44 * (int)sizeof(struct school_fish));
    CHECK_FLOAT(VARS(BOX)->extent, 50.0F);
    TASK->destructor(TASK);
    CHECK_INT(freed, 1);
}

TEST(the_extent_is_the_tanks_largest_side)
{
    int i;

    for (i = 0; i < 3; i++) {
        begin(4);
        TASK->step = beach_school_step;
        BOX->scl.x = i == 0 ? 80.0F : 10.0F;
        BOX->scl.y = i == 1 ? 80.0F : 20.0F;
        BOX->scl.z = i == 2 ? 80.0F : 30.0F;
        leave_range = 230410.0F; /* 480 squared and 10 */
        run(1);
        CHECK_FLOAT(VARS(BOX)->extent, 80.0F);
        leave_range = 202510.0F;
    }
}

TEST(a_school_can_leave_as_it_starts)
{
    begin(4);
    TASK->step = beach_school_step;
    allocated = 0;
    leaves = TRUE;
    run(1);
    CHECK_INT(allocated, 0);
    CHECK(TASK->step == beach_school_step);
}

TEST(the_fish_scatter_in_the_tank)
{
    struct school_fish *fish;

    begin_school(1);
    fish = FISH(0);
    memset(fish, 0x55, sizeof *fish);
    BOX->scl.y = 20.0F;
    roll_all(0.5F);
    rolls[0] = 0.0F;
    rolls[1] = 0.75F;
    rolls[2] = 0.25F;
    rolls[3] = 3.0F / 32768.0F; /* kind 1 */
    rolls[4] = 0.25F;
    beach_school_scatter(TASK);
    CHECK_FLOAT(fish->pos.x, -50.0F);
    CHECK_FLOAT(fish->pos.y, 10.0F);
    CHECK_FLOAT(fish->pos.z, -25.0F);
    CHECK_FLOAT(fish->speed.x, 0.0F);
    CHECK_FLOAT(fish->speed.y, 0.0F);
    CHECK_FLOAT(fish->speed.z, 0.0F);
    CHECK_INT(fish->flags, 1);
    CHECK_INT(fish->timer, 50);
    CHECK_INT(fish->pitch | fish->target_pitch, 0);
    CHECK_INT(fish->yaw | fish->target_yaw, 0);
    CHECK_INT(fish->heading, 0);
}

TEST(a_kind_3_is_rolled_twice)
{
    static const struct {
        int first, second, kind;
    } cases[] = {{0, 2, 1}, {1, 2, 2}, {2, 0, 1}, {2, 1, 2}, {2, 2, 3}};
    int i;

    for (i = 0; i < 5; i++) {
        begin_school(1);
        roll_all(0.5F);
        rolls[3] = (Float)cases[i].first / 32768.0F;
        rolls[4] = (Float)cases[i].second / 32768.0F;
        beach_school_scatter(TASK);
        CHECK_INT(FISH(0)->flags, cases[i].kind);
    }
}

/* ---- how many swim ------------------------------------------------------- */

TEST(fewer_fish_swim_farther_from_the_camera)
{
    static const struct {
        Float distance;
        int active;
    } cases[] = {{100.0F, 10}, {155.0F, 10}, {156.0F, 9},
                 {302.0F, 5},  {303.0F, 4},  {420.0F, 1},
                 {421.0F, 0},  {450.0F, 0},  {900.0F, 0}};
    int i;

    for (i = 0; i < 9; i++) {
        begin_school(10);
        camera.pos.z = 3000.0F + cases[i].distance;
        run(1);
        CHECK_INT(VARS(BOX)->active, cases[i].active);
        CHECK_INT(draws, cases[i].active);
        CHECK_INT(FISH(9)->timer, cases[i].active == 10 ? 999 : 1000);
        CHECK_INT(BOX->timer, 1);
    }
}

TEST(an_unseen_school_stands_still)
{
    begin_school(2);
    viewed = FALSE;
    run(1);
    CHECK_NEAR(asked_radius, 102.6025F, 1e-3F);
    CHECK_INT(BOX->timer, 0);
    CHECK_INT(FISH(0)->timer, 1000);
    viewed = TRUE;
    leaves = TRUE;
    run(1);
    CHECK_INT(BOX->timer, 0);
    leaves = FALSE;
    run(1);
    CHECK_NEAR(asked_radius, 106.6025F, 1e-3F); /* the draw's */
    CHECK_INT(BOX->timer, 1);
}

/* ---- how a fish swims ---------------------------------------------------- */

TEST(a_fish_moves_and_slows)
{
    struct school_fish *fish;

    begin_school(1);
    fish = FISH(0);
    fish->speed.x = 1.0F;
    fish->speed.y = 2.0F;
    fish->speed.z = -3.0F;
    run(1);
    CHECK_FLOAT(fish->pos.x, 1.0F);
    CHECK_FLOAT(fish->pos.y, 2.0F);
    CHECK_FLOAT(fish->pos.z, -3.0F);
    CHECK_NEAR(fish->speed.x, 0.98F, 1e-6F);
    CHECK_NEAR(fish->speed.y, 1.7000085F, 1e-6F);
    CHECK_NEAR(fish->speed.z, -2.94F, 1e-6F);
    CHECK_INT(fish->timer, 999);
    run(1);
    CHECK_NEAR(fish->pos.x, 1.98F, 1e-5F);
}

TEST(a_fish_turns_back_at_each_wall)
{
    int i, side;

    for (i = 0; i < 3; i++) {
        for (side = -1; side <= 1; side += 2) {
            struct school_fish *fish;
            Float *at, *speed;

            begin_school(1);
            fish = FISH(0);
            at = &fish->pos.x + i;
            speed = &fish->speed.x + i;
            *at = 48.5F * (Float)side;
            *speed = (Float)side;
            run(1);
            CHECK_FLOAT(*at, 49.5F * (Float)side);
            CHECK(*speed * (Float)side > 0.0F);
            *at = 49.0F * (Float)side; /* to 50 itself */
            *speed = (Float)side;
            run(1);
            CHECK_FLOAT(*at, 49.0F * (Float)side);
            CHECK_NEAR(*speed, (i == 1 ? -0.85F : -0.98F) * (Float)side, 1e-4F);
        }
    }
}

TEST(a_fish_flees_player_0)
{
    struct school_fish *fish = decider();

    hero.pos = BOX->pos;
    hero.pos.x += 24.0F;
    hero.pos.z -= 17.9F;
    fish->speed.y = 5.0F; /* it forgets how it swam */
    fish->pos.y = -5.0F;
    run(1);
    CHECK_NEAR(fish->speed.x, -0.7F * 24.0F / 29.9401F, 1e-4F);
    CHECK_NEAR(fish->speed.y, 0.0F, 1e-4F);
    CHECK_NEAR(fish->speed.z, 0.7F * 17.9F / 29.9401F, 1e-4F);
    CHECK_INT(fish->timer, 50);
    fish = decider(); /* 30 away is far enough */
    hero.pos = BOX->pos;
    hero.pos.y += 30.0F;
    fish->speed.x = 0.1F;
    run(1);
    CHECK_NEAR(fish->speed.x, 0.098F, 1e-6F);
    CHECK_INT(fish->timer, 0);
}

TEST(a_still_fish_pushes_off)
{
    struct school_fish *fish = decider();

    roll_all(0.5F);
    rolls[0] = 0.25F;
    rolls[1] = 1.0F - (1.0F / 32768.0F);
    rolls[2] = 0.0F;
    rolls[3] = 0.75F;
    run(1);
    CHECK_INT(fish->timer, 50);
    CHECK_NEAR(fish->speed.x, 0.7F, 1e-3F);
    CHECK_NEAR(fish->speed.y, -0.7F, 1e-3F);
    CHECK_NEAR(fish->speed.z, 0.35F, 1e-3F);
    fish = decider();
    fish->speed.x = 0.011F; /* 0.01078 once it slows */
    roll_all(0.75F);
    run(1);
    CHECK_NEAR(fish->speed.x, 0.01078F, 1e-6F);
    fish = decider();
    fish->speed.x = 0.0101F; /* 0.0099 */
    roll_all(0.75F);
    run(1);
    CHECK_NEAR(fish->speed.x, 0.3599F, 1e-4F);
}

TEST(one_decision_in_fifteen_nudges)
{
    int i;

    for (i = 0; i < 2; i++) {
        struct school_fish *fish = decider();

        fish->speed.x = 0.5F;
        roll_all(0.0F);
        rolls[0] = i ? 0.0668F : 0.0666F;
        rolls[1] = 0.75F;
        run(1);
        CHECK_NEAR(fish->speed.x, i ? 0.49F : 0.5F, 1e-5F);
        CHECK_NEAR(fish->speed.y, i ? 0.0F : -0.01F, 2e-5F);
        CHECK_NEAR(fish->speed.z, i ? 0.0F : -0.02F, 1e-5F);
    }
}

TEST(a_fish_decides_each_8th_step_once_its_timer_is_out)
{
    struct school_fish *fish;
    int i;

    begin_school(1);
    fish = FISH(0);
    roll_all(0.75F);
    fish->timer = 3; /* the step at 0 finds 2 */
    for (i = 0; i < 8; i++) {
        run(1);
        CHECK_NEAR(fish->speed.x, 0.0F, 1e-6F);
    }
    CHECK_INT(fish->timer, 0);
    run(1);
    CHECK_NEAR(fish->speed.x, 0.35F, 1e-4F);
    begin_school(3); /* those after it bring its turn on */
    roll_all(0.75F);
    for (i = 0; i < 3; i++) {
        FISH(i)->timer = 0;
    }
    BOX->timer = 6;
    run(1);
    CHECK_NEAR(FISH(0)->speed.x, 0.35F, 1e-4F);
    CHECK_NEAR(FISH(1)->speed.x, 0.0F, 1e-6F);
    CHECK_NEAR(FISH(2)->speed.x, 0.0F, 1e-6F);
}

/* ---- far from the camera ------------------------------------------------- */

TEST(a_moving_fish_becomes_far_past_100)
{
    int i;

    for (i = 0; i < 2; i++) {
        struct school_fish *fish = decider();

        fish->speed.x = 0.5F;
        fish->pos.z = i ? -1.0F : 1.0F;
        run(1);
        CHECK_INT(fish->flags, i ? 2 | FISH_FAR : 2);
        CHECK_NEAR(fish->speed.x, 0.49F, 1e-6F);
    }
}

TEST(a_far_fish_decides_eight_times_less)
{
    struct school_fish *fish;
    int i;

    begin_school(1);
    fish = FISH(0);
    camera.pos.z += 50.0F;
    roll_all(0.75F);
    fish->flags |= FISH_FAR;
    fish->timer = 0;
    BOX->timer = 8; /* 8 is skipped, and 9 to 63 shift to 1 to 7 */
    for (i = 8; i < 65; i++) {
        run(1);
        CHECK_NEAR(fish->speed.x, 0.0F, 1e-6F);
    }
    run(1); /* 65 shifts to 8 */
    CHECK_NEAR(fish->speed.x, 0.35F, 1e-4F);
    CHECK(fish->flags & FISH_FAR);
    camera.pos.z = 3050.0F;
    run(1);
    CHECK_INT(fish->flags, 2);
}

TEST(a_far_fish_skips_its_turn_each_8th_step)
{
    struct school_fish *fish;

    begin_school(1);
    fish = FISH(0);
    camera.pos.z += 50.0F;
    fish->flags |= FISH_FAR;
    fish->target_yaw = 1000;
    run(1);
    CHECK_INT(fish->yaw, 0);
    CHECK_INT(fish->timer, 999);
    CHECK_INT(BOX->timer, 1);
    run(1);
    CHECK_INT(fish->yaw, 120);
}

/* ---- how it turns -------------------------------------------------------- */

TEST(a_fish_turns_the_way_it_swims)
{
    struct school_fish *fish;

    begin_school(1);
    fish = FISH(0);
    fish->speed.x = 1.0F;
    fish->speed.z = 1.0F;
    fish->speed.y = 0.98F / 0.85F; /* as much as the others, once slowed */
    run(1);
    CHECK_NEAR((Float)fish->target_yaw, 8192.0F, 1.0F);
    CHECK_NEAR((Float)fish->target_pitch, -8192.0F, 1.0F);
    CHECK_NEAR((Float)fish->yaw, 983.0F, 1.0F);
    CHECK_NEAR((Float)fish->pitch, -983.0F, 1.0F);
    fish->speed.x = -1.0F;
    run(3); /* it aims each 4th step */
    CHECK_NEAR((Float)fish->target_yaw, 8192.0F, 1.0F);
    run(1);
    CHECK(fish->target_yaw < 0);
}

TEST(a_fish_with_no_speed_ahead_keeps_its_targets)
{
    struct school_fish *fish;

    begin_school(1);
    fish = FISH(0);
    fish->speed.x = 1.0F;
    fish->target_yaw = 1000;
    fish->target_pitch = -1000;
    run(1);
    CHECK_INT(fish->target_yaw, 1000);
    CHECK_INT(fish->target_pitch, -1000);
    CHECK_INT(fish->yaw, 120);
    CHECK_INT(fish->pitch, -120);
    fish->yaw = -0x7000; /* round the back, the short way */
    fish->target_yaw = 0x7000;
    run(1);
    CHECK_INT(fish->yaw, -0x7000 - 983);
}

TEST(a_fish_heads_for_the_camera_every_4th_step)
{
    struct school_fish *fish;

    begin_school(1);
    fish = FISH(0);
    camera.pos = BOX->pos;
    camera.pos.x += 100.0F;
    run(1);
    CHECK_NEAR((Float)fish->heading, 13107.0F, 1.0F);
    run(3);
    CHECK_NEAR((Float)fish->heading, 13107.0F, 1.0F);
    run(1);
    CHECK_NEAR((Float)fish->heading, 15728.0F, 2.0F);
    begin_school(1); /* in the tank's axes */
    fish = FISH(0);
    BOX->ang.y = 0x4000;
    fish->pos.x = 10.0F;
    camera.pos = BOX->pos;
    camera.pos.x += 100.0F;
    camera.pos.z -= 10.0F;
    run(1);
    CHECK_NEAR((Float)fish->heading, 0.0F, 2.0F);
}

/* ---- its draw ------------------------------------------------------------ */

TEST(a_fish_draws_a_fifth_side_on)
{
    begin_school(3);
    FISH(0)->flags = 1 | FISH_FAR;
    FISH(1)->flags = 2;
    FISH(2)->flags = 3;
    FISH(1)->pos.x = 10.0F;
    FISH(1)->heading = 1; /* turned back by a fifth of 0x3fff */
    FISH(2)->yaw = 0x4000;
    FISH(2)->heading = 0x4000 - 0x2000;
    FISH(2)->pitch = 0x2000;
    VARS(BOX)->active = 3;
    TASK->draw(TASK);
    CHECK_INT(draws, 3);
    CHECK_INT(drawn_kind[0], 1);
    CHECK_INT(drawn_kind[1], 2);
    CHECK_INT(drawn_kind[2], 3);
    CHECK_AT(drawn_at[0], 1000.0F, 2000.0F, 3000.0F);
    CHECK_AT(drawn_ahead[0], 1000.309F, 2000.0F, 3000.951F);
    CHECK_AT(drawn_at[1], 1010.0F, 2000.0F, 3000.0F);
    CHECK_AT(drawn_ahead[1], 1009.691F, 2000.0F, 3000.951F);
    CHECK_AT(drawn_ahead[2], 1000.698F, 1999.293F, 2999.889F);
    BOX->ang.y = 0x4000;
    draws = 0;
    TASK->draw(TASK);
    CHECK_AT(drawn_at[1], 1000.0F, 2000.0F, 2990.0F);
}

TEST(the_school_draws_on_the_frames_first_step)
{
    begin_school(2);
    VARS(BOX)->active = 1;
    TASK->draw(TASK);
    CHECK_INT(draws, 1);
    frame_step = 1;
    TASK->draw(TASK);
    frame_step = 0;
    viewed = FALSE;
    TASK->draw(TASK);
    viewed = TRUE;
    leaves = TRUE;
    TASK->draw(TASK);
    CHECK_INT(draws, 1);
}

/* ---- the picture between ------------------------------------------------- */

TEST(the_second_picture_draws_halfway)
{
    struct school_fish *fish, left;

    begin_school(1);
    fish = FISH(0);
    fish->speed.x = 4.0F;
    fish->speed.z = 2.0F;
    run(1);
    left = *fish;
    CHECK_FLOAT(left.pos.x, 4.0F);
    frame_redrawing = TRUE;
    draws = 0;
    TASK->draw(TASK);
    CHECK_AT(drawn_at[0], 1002.0F, 2000.0F, 3001.0F);
    CHECK_MEM(fish, &left, sizeof left); /* it is put back */
    now++; /* the store is another frame's */
    draws = 0;
    TASK->draw(TASK);
    CHECK_AT(drawn_at[0], 1004.0F, 2000.0F, 3002.0F);
    frame_redrawing = FALSE;
}

TEST(halfway_goes_the_short_way_round)
{
    struct school_fish *fish;

    begin_school(1);
    fish = FISH(0);
    run(1);
    found_fish[0].yaw = -0x7f00;
    fish->yaw = 0x7f00;
    found_fish[0].heading = -0x7f00;
    fish->heading = 0x7f00; /* both at 0x8000, a fifth of 0x4000 on */
    frame_redrawing = TRUE;
    draws = 0;
    TASK->draw(TASK);
    CHECK_AT(drawn_ahead[0], 999.691F, 2000.0F, 2999.049F);
    found_fish[0].yaw = fish->yaw = 0;
    found_fish[0].heading = 0;
    fish->heading = 0;
    found_fish[0].pitch = 0;
    fish->pitch = 0x4000;
    draws = 0;
    TASK->draw(TASK);
    CHECK_NEAR(drawn_ahead[0].y, 1999.293F, 2e-3F);
    frame_redrawing = FALSE;
}

TEST(the_store_holds_15_schools_and_450_fish)
{
    int i;

    begin_school(1);
    for (i = 0; i < 15; i++) {
        CHECK_PTR(beach_school_claim(&children[i].task, 30),
                  &found_fish[30 * i]);
    }
    CHECK_PTR(beach_school_claim(&children[15].task, 0), NULL);
    CHECK_PTR(beach_school_found(&children[15].task), NULL);
    CHECK_PTR(beach_school_found(&children[14].task), &found_schools[14]);
    /* one that claims again in vain loses its slot */
    CHECK_PTR(beach_school_claim(&children[14].task, 1), NULL);
    CHECK_PTR(beach_school_found(&children[14].task), NULL);
    CHECK_PTR(beach_school_found(&children[13].task), &found_schools[13]);
    now++;
    CHECK_PTR(beach_school_found(&children[13].task), NULL);
    CHECK_PTR(beach_school_claim(&children[0].task, 449), &found_fish[0]);
    CHECK_PTR(beach_school_claim(&children[1].task, 2), NULL);
    CHECK_PTR(beach_school_claim(&children[2].task, 1), &found_fish[449]);
    CHECK_INT(beach_school_found(&children[2].task)->count, 1);
}

TEST(a_school_the_store_lacks_draws_as_it_is)
{
    begin_school(1);
    (void)beach_school_claim(&children[5].task, FOUND_FISH);
    FISH(0)->speed.x = 4.0F;
    run(1);
    frame_redrawing = TRUE;
    draws = 0;
    TASK->draw(TASK);
    CHECK_AT(drawn_at[0], 1004.0F, 2000.0F, 3000.0F);
    frame_redrawing = FALSE;
}

/* ---- the set editor ------------------------------------------------------ */

TEST(the_editor_shows_the_tank)
{
    begin(9);
    TASK->step = beach_school_step;
    editing = TRUE;
    run(1);
    CHECK_INT(VARS(BOX)->count, 1);
    BOX->ang.y = 0x4000;
    BOX->ang.z = 0x109;
    run(1);
    CHECK_INT(texts, 4);
    CHECK_INT(numbers, 1);
    CHECK_INT(last_number, 9);
    CHECK_INT(cubes, 1);
    CHECK_AT(cube_at, 1000.0F, 2000.0F, 3000.0F);
    CHECK_AT(cube_side, 1000.0F, 2000.0F, 2990.0F);
    CHECK_INT(draws, 0);
    CHECK_INT(BOX->timer, 0);
}
