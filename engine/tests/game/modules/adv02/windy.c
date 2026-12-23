/* modules/adv02/windy.c: the whirlwind into Windy Valley, the cave's two
 * updrafts, what they blow about, and the leaves and board that drift */
#include "check.h"

#include "adv02/windy.c"

#include <ninja.h>
#include <string.h>

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define GUSTS 64

static NJS_MATRIX stack[16];
static struct task_work hero;
static struct particle_pool pool;
static struct particle gusts[GUSTS];
static NJS_MODEL models[4]; /* board, twig, leaf 1, leaf 2 */
static Bool editing, leaving, inside, no_gusts;
static int character, gust_count, gusts_killed, placements_killed;
static int lifts, trips, went_stage, went_act, entrance_set, flags_set;
static int last_flag, pictures;
static Float lift_now, asked_height;
static NJS_MODEL *pictured;
static NJS_POINT3 at, side, up;

int get_character(void)
{
    return character;
}

void event_flag_set(int flag)
{
    last_flag = flag;
    flags_set++;
}

Bool placement_editing(struct task *task)
{
    CHECK(task != NULL);
    return editing;
}

Bool placement_try_leave(struct task *task)
{
    CHECK(task != NULL);
    return leaving;
}

void placement_kill(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    placements_killed++;
}

int player_in_cylinder(NJS_POINT3 *pos, Float radius, Float height)
{
    CHECK_PTR(pos, &CHILD(0)->pos);
    CHECK_FLOAT(radius, 30.0F);
    asked_height = height;
    return inside;
}

void player_updraft(Sint8 player, Float x, Float y, Float z)
{
    CHECK_INT(player, 0);
    CHECK_FLOAT(x, 0.0F);
    CHECK_FLOAT(z, 0.0F);
    lift_now = y;
    lifts++;
}

void stage_set_entrance(Sint8 entrance)
{
    entrance_set = entrance;
}

void story_go_to(int stage, int act)
{
    went_stage = stage;
    went_act = act;
    trips++;
}

struct particle *particle_alloc(struct particle_pool *from,
                                void (*step)(struct particle *particle,
                                             struct particle_pool *pool))
{
    CHECK_PTR(from, &pool);
    if (no_gusts) {
        return NULL;
    }
    CHECK(gust_count < GUSTS);
    gusts[gust_count].step = step;
    return &gusts[gust_count++];
}

void particle_kill(struct particle *particle)
{
    CHECK(particle != NULL);
    gusts_killed++;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

void draw_model(NJS_MODEL *model)
{
    pictured = model;
    at = placed(0.0F, 0.0F, 0.0F);
    side = placed(1.0F, 0.0F, 0.0F);
    up = placed(0.0F, 1.0F, 0.0F);
    pictures++;
}

static void begin(void (*step)(struct task *task))
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    memset(&hero, 0, sizeof hero);
    memset(gusts, 0, sizeof gusts);
    player_work[0] = &hero;
    dust_glow_pool.pool = &pool;
    windy_board_object->model = &models[0];
    windy_twig_object.model = &models[1];
    windy_leaf_1_object->model = &models[2];
    windy_leaf_2_object->model = &models[3];
    windy_entrance_work = NULL;
    character = CHARACTER_SONIC;
    editing = leaving = inside = no_gusts = FALSE;
    event_flags[FLAG_SONIC_MR_WINDY_STONE] = 0;
    event_flags[FLAG_TAILS_MR_WINDY_STONE] = 0;
    event_flags[FLAG_E102_MR_WINDY_STONE] = 0;
    gust_count = gusts_killed = placements_killed = lifts = trips = 0;
    went_stage = went_act = entrance_set = -1;
    flags_set = pictures = 0;
    task_create(TASK_WORK, 3, step);
    CHILD(0)->pos.x = 100.0F;
    CHILD(0)->pos.y = 10.0F;
    CHILD(0)->pos.z = 50.0F;
    hero.pos.y = 10.0F;
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* ---- the whirlwind ------------------------------------------------------- */

TEST(a_still_whirlwind_throws_up_leaves)
{
    begin(windy_entrance_step);
    run(8);
    CHECK_INT(CHILD(0)->mode, WINDY_STILL);
    CHECK_INT(made, 1);
    rolls[0] = 0.9F;
    rolls[1] = 0.2F;
    roll = 0;
    run(1);
    CHECK_INT(made, 2);
    CHECK_NEAR(CHILD(1)->pos.x, 112.0F, 1e-2F);
    CHECK_FLOAT(CHILD(1)->pos.y, 10.0F);
    CHECK_NEAR(CHILD(1)->pos.z, 41.0F, 1e-2F);
    CHECK_FLOAT(LEAF(CHILD(1))->top, 30.0F);
    CHECK(children[1].task.step == windy_leaf_2_step);
    run(7);
    CHECK_INT(made, 2);
    no_tasks = TRUE;
    run(1);
    no_tasks = FALSE;
    CHECK_INT(made, 2);
    run(8);
    CHECK_INT(made, 3);
    children[0].task.draw(&children[0].task); /* it draws nothing */
    CHECK_INT(pictures, 0);
}

TEST(its_lift_builds_to_half)
{
    Float lift = 0.0F;
    int i;

    begin(windy_entrance_step);
    inside = TRUE;
    run(1);
    CHECK_INT(lifts, 0);
    for (i = 1; i <= 20; i++) {
        run(1);
        lift += (njSin(i * 0x800) + 1.0F) * 0.05F;
        CHECK_NEAR(lift_now, lift < 0.5F ? lift : 0.5F, 1e-4F);
        CHECK_FLOAT(asked_height, 10.0F);
        CHECK_INT(lifts, i);
    }
    CHECK_FLOAT(lift_now, 0.5F);
    inside = FALSE;
    run(5);
    CHECK_INT(lifts, 20);
    CHECK_INT(trips, 0);
}

TEST(one_whirlwind_runs_at_a_time)
{
    begin(windy_entrance_step);
    run(1);
    task_create(TASK_WORK, 3, windy_entrance_step);
    STEP_CHILD(1);
    CHECK_INT(CHILD(1)->mode, WINDY_INIT);
    children[0].task.destructor(&children[0].task);
    STEP_CHILD(1);
    CHECK_INT(CHILD(1)->mode, WINDY_STILL);
    CHECK_PTR(windy_entrance_work, CHILD(1));
}

TEST(the_stone_opens_the_way)
{
    static const struct {
        int character, stone, opened;
    } cases[] = {
        {CHARACTER_SONIC, FLAG_SONIC_MR_WINDY_STONE,
         FLAG_SONIC_MR_ENTRANCE_WINDY},
        {CHARACTER_TAILS, FLAG_TAILS_MR_WINDY_STONE,
         FLAG_TAILS_MR_ENTRANCE_WINDY},
        {CHARACTER_E102, FLAG_E102_MR_WINDY_STONE, FLAG_E102_MR_ENTRANCE_WINDY},
    };
    int i;

    for (i = 0; i < 3; i++) {
        begin(windy_entrance_step);
        character = cases[i].character;
        event_flags[cases[(i + 1) % 3].stone] = 1; /* another's */
        run(5);
        CHECK_INT(CHILD(0)->mode, WINDY_STILL);
        CHECK_INT(flags_set, 0);
        event_flags[cases[i].stone] = 1;
        run(1);
        CHECK_INT(CHILD(0)->mode, WINDY_BLOWING);
        CHECK_INT(flags_set, 1);
        CHECK_INT(last_flag, cases[i].opened);
    }
}

TEST(the_others_have_no_stone)
{
    static const int others[] = {CHARACTER_EGGMAN, CHARACTER_KNUCKLES,
                                 CHARACTER_TIKAL, CHARACTER_AMY, CHARACTER_BIG};
    int i;

    begin(windy_entrance_step);
    event_flags[FLAG_SONIC_MR_WINDY_STONE] = 1;
    event_flags[FLAG_TAILS_MR_WINDY_STONE] = 1;
    event_flags[FLAG_E102_MR_WINDY_STONE] = 1;
    for (i = 0; i < 5; i++) {
        character = others[i];
        CHECK_INT(windy_stone_set(), FALSE);
        windy_entrance_open();
    }
    CHECK_INT(flags_set, 0);
}

/* the whirlwind blowing, a multiple of 4 steps in */
static void begin_blowing(void)
{
    begin(windy_entrance_step);
    CHILD(0)->mode = WINDY_BLOWING;
    UPDRAFT(CHILD(0))->lift = 0.5F;
    STEPS(CHILD(0)) = 0;
}

TEST(a_blowing_whirlwind_raises_debris)
{
    begin_blowing();
    run(8);
    CHECK_INT(gust_count, 4);
    CHECK_INT(made, 1 + 8 + 2);
    CHECK_INT(TASK_TIMER(CHILD(1)), 40);
    CHECK_INT(TASK_TIMER(CHILD(2)), 80);
    CHECK_FLOAT(CHILD(1)->pos.y, -10.0F);
    CHECK_FLOAT(CHILD(2)->pos.y, -10.0F);
}

TEST(its_lift_weakens_with_height)
{
    begin_blowing();
    run(1);
    CHECK_INT(lifts, 0);
    CHECK_FLOAT(asked_height, 100.0F);
    inside = TRUE;
    run(1);
    CHECK_FLOAT(lift_now, 0.5F);
    hero.pos.y = 20.0F;
    run(1);
    CHECK_NEAR(lift_now, 0.3F, 1e-5F);
    hero.pos.y = 34.4F;
    run(1);
    CHECK_NEAR(lift_now, 0.012F, 1e-4F);
    hero.pos.y = 60.0F;
    run(1);
    CHECK_FLOAT(lift_now, 0.01F);
    hero.pos.y = 0.0F; /* and grows below it */
    run(1);
    CHECK_NEAR(lift_now, 0.7F, 1e-5F);
}

TEST(a_ride_of_21_steps_goes_to_windy_valley)
{
    int i;

    for (i = 0; i < 2; i++) {
        begin_blowing();
        character = i ? CHARACTER_TAILS : CHARACTER_E102;
        inside = TRUE;
        run(20);
        inside = FALSE; /* a step out starts the count again */
        run(1);
        inside = TRUE;
        run(20);
        CHECK_INT(trips, 0);
        run(1);
        CHECK_INT(trips, 1);
        CHECK_INT(went_stage, STAGE_WINDY);
        CHECK_INT(went_act, i ? 2 : 0);
        run(30);
        CHECK_INT(trips, 1);
        CHILD(0)->mode = WINDY_GONE;
        run(1);
        CHECK_INT(placements_killed, 1);
        memset(children, 0, sizeof children);
    }
}

TEST(winds_leave_with_their_placement)
{
    begin_blowing();
    leaving = TRUE;
    run(1);
    CHECK_INT(made, 1);
    begin(windy_cave_up_step);
    leaving = TRUE;
    run(1);
    CHECK_INT(CHILD(0)->mode, CAVE_INIT);
    begin(windy_cave_down_step);
    leaving = TRUE;
    run(1);
    CHECK_INT(CHILD(0)->mode, CAVE_INIT);
}

/* ---- the cave ------------------------------------------------------------ */

TEST(the_updraft_up_goes_to_the_island)
{
    begin(windy_cave_up_step);
    editing = TRUE;
    run(1);
    CHECK_INT(CHILD(0)->mode, CAVE_INIT);
    editing = FALSE;
    run(1);
    CHECK_INT(made, 1);
    inside = TRUE;
    hero.pos.y = 20.0F;
    run(8);
    CHECK_NEAR(lift_now, 0.5F, 1e-5F);
    CHECK_FLOAT(asked_height, 100.0F);
    CHECK_INT(gust_count, 4);
    CHECK_INT(made, 1 + 8 + 2);
    hero.pos.y = 90.0F;
    run(12);
    CHECK_FLOAT(lift_now, 0.01F);
    CHECK_INT(trips, 0);
    run(1);
    CHECK_INT(trips, 1);
    CHECK_INT(entrance_set, 0);
    CHECK_INT(went_stage, STAGE_MYSTIC_RUINS);
    CHECK_INT(went_act, MYSTIC_RUINS_ISLAND);
    inside = FALSE;
    run(1);
    CHECK_INT(TASK_TIMER(CHILD(0)), 0);
    CHILD(0)->mode = CAVE_GONE;
    run(1);
    CHECK_INT(placements_killed, 1);
}

TEST(the_updraft_down_weakens_once_he_goes)
{
    begin(windy_cave_down_step);
    editing = TRUE;
    run(1);
    CHECK_INT(CHILD(0)->mode, CAVE_INIT);
    editing = FALSE;
    run(1);
    inside = TRUE;
    run(20);
    CHECK_FLOAT(lift_now, 0.7F);
    CHECK_INT(trips, 0);
    run(1);
    CHECK_INT(trips, 1);
    CHECK_INT(entrance_set, 1);
    CHECK_INT(went_stage, STAGE_MYSTIC_RUINS);
    CHECK_INT(went_act, MYSTIC_RUINS_STATION);
    CHECK_FLOAT(UPDRAFT(CHILD(0))->lift, 0.7F);
    run(1);
    CHECK_FLOAT(lift_now, 0.7F);
    run(1);
    CHECK_NEAR(lift_now, 0.68F, 1e-5F);
    run(50);
    CHECK_FLOAT(lift_now, 0.01F);
    CHECK_INT(trips, 1);
    inside = FALSE;
    run(1);
    CHECK_FLOAT(UPDRAFT(CHILD(0))->lift, 0.7F);
    CHECK_INT(TASK_TIMER(CHILD(0)), 0);
    CHECK_INT(made, 1); /* it raises nothing */
}

/* ---- what they blow about ------------------------------------------------ */

TEST(a_gust_rises_for_60_steps)
{
    struct particle *gust = &gusts[0];
    int i;

    begin(windy_entrance_step);
    rolls[0] = 1.0F / 4.0F;
    rolls[1] = 3.0F / 4.0F;
    rolls[2] = 0.8F;
    rolls[3] = 0.5F;
    rolls[4] = 0.5F;
    rolls[5] = 0.25F;
    roll = 0;
    windy_gust_create(CHILD(0), 30.0F);
    CHECK_NEAR(gust->pos.x, 85.0F, 1e-2F);
    CHECK_FLOAT(gust->pos.y, 10.0F);
    CHECK_NEAR(gust->pos.z, 65.0F, 1e-2F);
    CHECK_INT(gust->frame, 3);
    CHECK_NEAR(gust->speed.y, 4.5F, 1e-3F);
    CHECK_NEAR(gust->scale, 0.75F, 1e-3F);
    CHECK_FLOAT(gust->color.a, 0.15F);
    CHECK_FLOAT(gust->depth, -20.0F);
    for (i = 0; i < 60; i++) {
        gust->step(gust, &pool);
    }
    CHECK_INT(gusts_killed, 0);
    CHECK_NEAR(gust->pos.y, 280.0F, 0.1F);
    gust->step(gust, &pool);
    CHECK_INT(gusts_killed, 1);
    CHECK_NEAR(gust->pos.y, 280.0F, 0.1F);
    no_gusts = TRUE;
    windy_gust_create(CHILD(0), 30.0F);
    CHECK_INT(gust_count, 1);
}

TEST(a_gust_turns_on_the_way_it_leans)
{
    struct particle *gust = &gusts[0];

    begin(windy_entrance_step);
    windy_gust_create(CHILD(0), 30.0F);
    gust->ang = 10;
    gust->step(gust, &pool);
    CHECK_INT(gust->ang, 74);
    gust->ang = 0;
    gust->step(gust, &pool);
    gust->step(gust, &pool);
    CHECK_INT(gust->ang, -128);
}

TEST(a_big_leaf_spins_up_and_ends)
{
    struct task_work *leaf;

    begin(windy_entrance_step);
    rolls[0] = 0.25F;
    rolls[1] = 0.5F;
    rolls[2] = 0.75F;
    rolls[3] = 0.25F;
    rolls[4] = 0.75F; /* its spins, and then its angles at 0 */
    rolls[5] = 1.0F - (1.0F / 8.0F);
    rolls[6] = rolls[7] = 0.0F;
    roll = 0;
    windy_debris_leaves(1.0F, 2.0F, 3.0F, 40.0F);
    leaf = CHILD(1);
    CHECK_PTR(DEBRIS(leaf)->model, &models[3]);
    CHECK_NEAR(leaf->scl.x, 5.0F, 1e-3F);
    CHECK_NEAR(leaf->scl.y, 1.75F, 1e-3F);
    CHECK_NEAR(leaf->pos.x, 21.0F, 1e-2F);
    CHECK_FLOAT(leaf->pos.y, 2.0F);
    CHECK_NEAR(leaf->pos.z, -17.0F, 1e-2F);
    STEP_CHILD(1);
    CHECK_INT(DEBRIS(leaf)->spin_x, 512);
    CHECK_INT(DEBRIS(leaf)->spin_z, 768);
    CHECK_INT(pictures, 1);
    CHECK_PTR(pictured, &models[3]);
    CHECK_AT(side, 26.0F, 2.0F, -17.0F);
    STEP_CHILD(1);
    CHECK_INT(leaf->ang.x, 512);
    CHECK_INT(leaf->ang.z, 768);
    CHECK_NEAR(leaf->pos.y, 3.75F, 1e-3F);
    while (TASK_TIMER(leaf) > 0) {
        STEP_CHILD(1);
    }
    CHECK_INT(killed, 0);
    CHECK_INT(pictures, 41);
    STEP_CHILD(1);
    CHECK_INT(killed, 1);
    CHECK_INT(pictures, 41);
}

TEST(a_bit_is_of_one_of_three_things)
{
    static const Float shares[] = {0.0F, 0.32F, 0.34F, 0.65F, 0.67F, 0.999F};
    int i;

    begin(windy_entrance_step);
    for (i = 0; i < 6; i++) {
        roll_all(0.25F);
        rolls[0] = shares[i];
        windy_debris_scatter(1.0F, 2.0F, 3.0F, 30.0F);
        CHECK_PTR(DEBRIS(CHILD(1 + i))->model, &models[i / 2]);
        CHECK_NEAR(CHILD(1 + i)->scl.x, 2.5F, 1e-3F);
        CHECK_NEAR(CHILD(1 + i)->scl.y, 1.125F, 1e-3F);
        CHECK_NEAR(CHILD(1 + i)->pos.x, -14.0F, 1e-2F);
        CHECK_NEAR(CHILD(1 + i)->pos.z, -12.0F, 1e-2F);
        CHECK_INT(TASK_TIMER(CHILD(1 + i)), 80);
    }
    no_tasks = TRUE;
    windy_debris_scatter(1.0F, 2.0F, 3.0F, 30.0F);
    windy_debris_leaves(1.0F, 2.0F, 3.0F, 30.0F);
    CHECK_INT(made, 7);
}

/* ---- the whirlwind's leaf ------------------------------------------------ */

TEST(a_leaf_sets_out_by_the_rolls)
{
    struct task_work *leaf = CHILD(0);

    begin(windy_leaf_2_step);
    rolls[0] = 0.75F;
    rolls[1] = 0.25F;
    rolls[2] = 0.125F;
    rolls[3] = 0.25F;
    rolls[4] = 0.6F;
    rolls[5] = 0.7F;
    rolls[6] = 0.5F;
    rolls[7] = 0.5F;
    roll = 0;
    run(1);
    CHECK_NEAR(leaf->scl.x, 0.25F, 1e-3F);
    CHECK_NEAR(leaf->scl.z, -0.25F, 1e-3F);
    CHECK_FLOAT(leaf->scl.y, 0.0F);
    CHECK_INT(LEAF(leaf)->spin_x, 655);
    CHECK_INT(LEAF(leaf)->spin_y, 1310);
    CHECK_NEAR(leaf->ang.y, 0x2000 + 1310, 2.0F);
    CHECK_NEAR(leaf->ang.x, 0x4000 + 655, 2.0F);
    CHECK_INT(leaf->tick, 112);
    CHECK_INT(LEAF(leaf)->kind, 1);
    CHECK_NEAR(leaf->pos.x, 100.25F, 1e-3F);
    CHECK_NEAR(leaf->pos.z, 49.75F, 1e-3F);
    CHECK_PTR(pictured, &models[3]);
    CHECK_AT(at, 100.25F, 10.0F, 49.75F);
}

TEST(a_leaf_bobs_about_its_top)
{
    struct task_work *leaf = CHILD(0);

    begin(windy_leaf_2_step);
    LEAF(leaf)->top = 10.05F;
    run(1);
    CHECK_INT(leaf->mode, LEAF_RISING);
    LEAF(leaf)->spin_x = LEAF(leaf)->spin_y = 0;
    leaf->ang.x = 0x2000; /* its lift's phase, doubled, at the crest */
    leaf->ang.y = 0;
    leaf->scl.x = leaf->scl.z = 0.0F;
    run(1);
    CHECK_NEAR(leaf->scl.y, 0.15F, 1e-4F);
    CHECK_NEAR(leaf->scl.x, 0.0F, 1e-6F);
    CHECK_NEAR(leaf->scl.z, 0.05F, 1e-6F);
    CHECK_NEAR(leaf->pos.y, 10.15F, 1e-4F);
    run(1);
    CHECK_INT(leaf->mode, LEAF_FALLING);
    CHECK_NEAR(leaf->scl.y, 0.3F, 1e-4F);
    run(1);
    CHECK_NEAR(leaf->scl.y, 0.25F, 1e-4F);
    leaf->scl.y = -0.48F;
    leaf->pos.y = 20.0F;
    run(1);
    CHECK_FLOAT(leaf->scl.y, -0.5F);
    leaf->pos.y = 9.0F;
    run(1);
    CHECK_INT(leaf->mode, LEAF_RISING);
}

TEST(a_leaf_ends_after_181_steps)
{
    begin(windy_leaf_2_step);
    run(180);
    CHECK_INT(killed, 0);
    run(1);
    CHECK_INT(killed, 1);
    CHECK_INT(pictures, 181);
}

TEST(a_leaf_is_drawn_at_its_scale)
{
    struct task_work *leaf = CHILD(0);

    begin(windy_leaf_2_step);
    leaf->tick = 40;
    leaf->ang.z = 0x4000;
    windy_leaf_2_draw(&children[0].task);
    CHECK_AT(side, 100.0F, 12.5F, 50.0F);
    leaf->ang.z = 0;
    leaf->ang.y = 0x4000;
    windy_leaf_2_draw(&children[0].task);
    CHECK_AT(side, 100.0F, 10.0F, 47.5F);
}

/* ---- the drifts, a board and a leaf alike -------------------------------- */

static const struct {
    void (*step)(struct task *task);
    NJS_MODEL *model;
} drifts[2] = {
    {windy_board_step, &models[0]},
    {windy_leaf_1_step, &models[2]},
};

#define EACH_DRIFT(i) for ((i) = 0; (i) < 2; (i)++)

TEST(a_drift_bobs_and_tilts)
{
    struct task_work *drift = CHILD(0);
    int i;

    EACH_DRIFT(i)
    {
        begin(drifts[i].step);
        rolls[0] = 0.75F;
        rolls[1] = 0.625F;
        rolls[2] = 0.0F;
        roll = 0;
        drift->scl.x = 2.0F;
        drift->scl.y = 0.2F; /* bobs this far up */
        run(1);
        CHECK_INT(drift->mode, DRIFT_RISING);
        CHECK_NEAR(DRIFT(drift)->top, 10.2F, 1e-4F);
        CHECK_INT(DRIFT(drift)->sway_speed_x, 1024);
        CHECK_INT(DRIFT(drift)->sway_speed_z, 512);
        CHECK_FLOAT(drift->scl.y, 0.0F);
        TASK_TIMER(drift) = 0x3800;
        run(1);
        CHECK_NEAR(drift->scl.y, 0.075F, 1e-4F);
        CHECK_NEAR(drift->ang.x, 4096.0F * njSin(1024), 1.0F);
        CHECK_NEAR(drift->ang.z, 4096.0F * njSin(512), 1.0F);
        drift->pos.y = 10.3F;
        run(1);
        CHECK_INT(drift->mode, DRIFT_FALLING);
        CHECK_INT(DRIFT(drift)->sway_x, 2048);
        drift->scl.y = 0.1F;
        run(1);
        CHECK_NEAR(drift->scl.y, 0.02F, 1e-5F);
        CHECK_INT(DRIFT(drift)->sway_x, 1024);
        CHECK_INT(DRIFT(drift)->sway_z, 512);
        drift->scl.y = -0.38F;
        run(1);
        CHECK_FLOAT(drift->scl.y, -0.4F);
        drift->pos.y = 10.0F;
        run(1);
        CHECK_INT(drift->mode, DRIFT_RISING);
        drift->scl.y = 0.99F;
        TASK_TIMER(drift) = 0x3800;
        run(1);
        CHECK_FLOAT(drift->scl.y, 1.0F);
        CHECK_INT(pictures, 7);
        CHECK_PTR(pictured, drifts[i].model);
        children[0].task.destructor(&children[0].task);
    }
}

TEST(a_drift_blows_away_once_the_stone_is_set)
{
    struct task_work *drift = CHILD(0);
    int i;

    EACH_DRIFT(i)
    {
        begin(drifts[i].step);
        run(1);
        event_flags[FLAG_SONIC_MR_WINDY_STONE] = 1;
        drift->mode = i ? DRIFT_RISING : DRIFT_FALLING;
        drift->pos.y = 0.0F;
        run(3);
        CHECK_INT(drift->mode, DRIFT_AWAY);
        CHECK_NEAR(drift->pos.y, 1.2F, 1e-4F);
        run(20);
        CHECK_FLOAT(drift->scl.y, 2.0F);
    }
}

TEST(a_drift_never_starts_past_the_stone)
{
    int i;

    EACH_DRIFT(i)
    {
        begin(drifts[i].step);
        event_flags[FLAG_SONIC_MR_WINDY_STONE] = 1;
        run(3);
        CHECK_INT(CHILD(0)->mode, DRIFT_GONE);
        CHECK_INT(pictures, 0);
        CHECK_FLOAT(CHILD(0)->pos.y, 10.0F);
    }
}

TEST(a_drift_only_draws_for_the_editor)
{
    struct task_work *drift = CHILD(0);
    int i;

    EACH_DRIFT(i)
    {
        begin(drifts[i].step);
        editing = TRUE;
        drift->scl.x = 2.0F;
        drift->ang.x = 0x4000;
        drift->ang.z = 0x4000;
        run(1);
        CHECK_INT(drift->mode, DRIFT_INIT);
        CHECK_INT(pictures, 1);
        CHECK_PTR(pictured, drifts[i].model);
        CHECK_AT(side, 100.0F, 12.0F, 50.0F);
        CHECK_AT(up, 100.0F, 10.0F, 52.0F);
        drift->ang.y = 0x4000;
        run(1);
        CHECK_AT(up, 102.0F, 10.0F, 50.0F);
        editing = FALSE;
        leaving = TRUE;
        run(1);
        CHECK_INT(pictures, 2);
    }
}
