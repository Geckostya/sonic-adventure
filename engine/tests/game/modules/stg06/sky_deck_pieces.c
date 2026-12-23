/* modules/stg06/sky_deck.c: the set pieces. the plain ones and their
 * shadows and worlds, the drums player 0 clings to, the ladders, bars and
 * fences he climbs, the arm he swings down, and the flaps */
#include "check.h"

#include <ninja.h>

/* the alpha the last shadow drew in: no other piece sets one */
static Float shadow_alpha;

static void take_material(NJS_ARGB *material)
{
    if (material->a != 0.0F) {
        shadow_alpha = material->a;
    }
}

#define njSetConstantMaterial take_material
#include "stg06/sky_deck.c"

#include "modules/stg06/deck.h"

static NJS_MODEL solid_model = {.center = {10.0F, 0.0F, 0.0F}, .r = 100.0F};
static NJS_OBJECT solid = {.model = &solid_model};
static Float drawn_frame;
static int motions, ledges, hangs;
static struct angles hero_ang;

void draw_motion(NJS_OBJECT *object, NJS_MOTION *motion, Float frame)
{
    CHECK(object != NULL);
    CHECK(motion != NULL);
    drawn_frame = frame;
    motions++;
}

void path_ledge_step(struct task *task)
{
    CHECK(task != NULL);
    ledges++;
}

void path_hang_step(struct task *task)
{
    CHECK(task != NULL);
    hangs++;
}

void player_circle(Uint8 player, struct task *task)
{
    CHECK_INT(player, 0);
    hero_state.held = task;
    say("cling;");
}

void player_set_angles(Uint8 player, Angle x, Angle y, Angle z)
{
    CHECK_INT(player, 0);
    CHECK_INT(x, 0);
    CHECK_INT(z, 0);
    hero_ang.y = (Uint16)y;
}

void player_set_position(Uint8 player, Float x, Float y, Float z)
{
    CHECK_INT(player, 0);
    hero.pos.x = x;
    hero.pos.y = y;
    hero.pos.z = z;
}

static void begin(void)
{
    size_t i;

    deck_begin();
    for (i = 0; i < sizeof sky_deck_models / sizeof sky_deck_models[0]; i++) {
        if (sky_deck_models[i].world != NULL) {
            sky_deck_models[i].world = &solid;
        }
    }
    motions = ledges = hangs = 0;
    shadow_alpha = 0.0F;
    sky_deck_sky_pos.y = 0.0F;
    sky_deck_roll = sky_deck_swing = 0;
    hang_a_down = FALSE;
}

static void step(struct task *task)
{
    task->step(task);
}

/* ---- the plain pieces ---------------------------------------------------- */

TEST(each_piece_has_its_model)
{
    static const struct {
        void (*step)(struct task *task);
        int model, tick;
    } pieces[] = {
        {edge_0_step, 4, 0},      {branch_l_step, 5, 0},
        {branch_s_step, 6, 0},    {pole_s_step, 15, 0},
        {pole_l_step, 16, 0},     {base_l_step, 18, 0},
        {rest_6_step, 22, 0},     {rest_45_step, 23, 0},
        {block_0_step, 24, 0},    {block_1_step, 25, 0},
        {block_2_step, 26, 0},    {block_3_step, 27, 0},
        {block_4_step, 28, 0},    {block_5_step, 29, 0},
        {cover_step, 30, 0},      {screw_step, 31, 0},
        {launcher_step, 32, 0},   {block_6_step, 33, 0},
        {block_7_step, 34, 0},    {rail_l_step, 41, 0},
        {rail_s_step, 42, 0},     {fun_0c90226c, 43, 0},
        {lantern_step, 44, 0},    {tower_i_step, 47, 0},
        {rest_9_step, 48, 0},     {fun_0c902284, 49, 0},
        {cold_fan_step, 50, 8},   {fun_0c902290, 51, 9},
        {fun_0c902296, 52, 0},    {fun_0c90229c, 53, 0},
        {fun_0c9022a2, 54, 0},    {fun_0c9022a8, 55, 0},
        {fun_0c9022ae, 56, 0},    {fun_0c9022b4, 57, 0},
        {carrier_step, 58, 0},    {carrier2_step, 75, 0},
        {carrier3_step, 76, 0},   {fun_0c9022cc, 60, 0},
        {fun_0c9022d2, 61, 0},    {fun_0c9022d8, 62, 0},
        {fun_0c9022de, 63, 0},    {fun_0c9022e4, 64, 0},
        {ctrltower_step, 65, 10}, {scope_step, 68, 0},
        {edge_step, 70, 0},       {la_step, 71, 0},
        {lb_step, 72, 0},         {lc_step, 73, 0},
        {stop_step, 74, 0},       {s_wing_step, 77, 0},
        {s_map_step, 78, 0},      {s_obj_step, 79, 0},
        {s_eng_step, 80, 0},
    };
    struct task *task;
    size_t i;

    for (i = 0; i < sizeof pieces / sizeof pieces[0]; i++) {
        begin();
        task = place(pieces[i].step, 0.0F, 0.0F, 0.0F);
        step(task);
        CHECK_INT(task->work->submode, pieces[i].model);
        CHECK_INT(task->work->tick, pieces[i].tick);
        CHECK_INT(trees + motions,
                  sky_deck_models[pieces[i].model].object != NULL);
        CHECK_INT(motions, pieces[i].tick != 0);
        CHECK_INT(lent, sky_deck_models[pieces[i].model].world != NULL);
    }
}

TEST(a_piece_is_solid_while_it_lives)
{
    struct task *task;

    begin();
    task = place(edge_0_step, 5.0F, 6.0F, 7.0F);
    task->work->ang.y = 0x1234;
    step(task);
    CHECK(strncmp(fight_log, "add ", 4) == 0);
    CHECK_FLOAT(lent_objects[0].pos[0], 5.0F);
    CHECK_FLOAT(lent_objects[0].pos[1], 6.0F);
    CHECK_FLOAT(lent_objects[0].pos[2], 7.0F);
    CHECK_INT(lent_objects[0].ang[1], 0x1234);
    CHECK_FLOAT(lent_objects[0].scl[2], 1.0F);
    CHECK_INT(lent_objects[0].evalflags, NJD_EVAL_BREAK);
    CHECK_PTR(lent_objects[0].model, &solid_model);
    step(task);
    CHECK_INT(lent, 1);
    fight_log[0] = 0;
    task->destructor(task);
    CHECK_LOG("remove;free;");
    task->destructor(task);
    CHECK_LOG("");
}

TEST(a_piece_is_tested_only_near_player_0)
{
    struct task *task;

    begin();
    task = place(edge_0_step, 0.0F, 0.0F, 0.0F);
    hero.pos.x = 159.0F; /* its center's 10 and 150 */
    step(task);
    CHECK_INT(task->work->flags & WORLD_TESTED, WORLD_TESTED);
    hero.pos.x = 161.0F;
    step(task);
    CHECK_INT(task->work->flags & WORLD_TESTED, 0);
    task->work->ang.y = 0x8000; /* turned, its center is over there */
    hero.pos.x = -159.0F;
    step(task);
    CHECK_INT(task->work->flags & WORLD_TESTED, WORLD_TESTED);
}

TEST(a_piece_the_collapse_reaches_drifts_away)
{
    struct task *task;

    begin();
    collapsed = TRUE;
    task = place(edge_0_step, 0.0F, 0.0F, 0.0F);
    leaves = TRUE; /* not yet run, it is placed again */
    step(task);
    CHECK_LOG("");
    leaves = FALSE;
    step(task);
    CHECK_FLOAT(task->work->pos.y, 0.0F);
    step(task);
    step(task);
    CHECK_INT(task->work->ang.z, 64);
    CHECK_FLOAT(task->work->pos.y, -1.8F);
    CHECK_FLOAT(task->work->pos.x, 3.6F);
    fight_log[0] = 0;
    leaves = TRUE;
    step(task);
    CHECK_LOG("gone;");
    collapsed = FALSE;
    step(task);
    CHECK_LOG("");
}

TEST(the_editor_only_draws_a_piece)
{
    struct task *task;

    begin();
    editing = TRUE;
    task = place(edge_0_step, 0.0F, 0.0F, 0.0F);
    step(task);
    CHECK_INT(trees, 1);
    CHECK_INT(lent, 0);
    CHECK_INT(task->work->mode, MODEL_START);
    editing = FALSE;
    frame_step = 1; /* a second step of the frame draws nothing */
    step(task);
    CHECK_INT(trees, 1);
    CHECK_INT(lent, 1);
}

TEST(a_number_out_of_the_table_is_the_first)
{
    struct task *task;

    begin();
    task = place(edge_0_step, 0.0F, 0.0F, 0.0F);
    sky_deck_model_step(task, 81, -1);
    CHECK_INT(task->work->submode, 0);
    sky_deck_model_step(task, 80, -1);
    CHECK_INT(task->work->submode, 80);
    sky_deck_model_step(task, -1, 11);
    CHECK_INT(task->work->submode, 0);
    CHECK_INT(task->work->tick, 1);
}

TEST(a_moving_piece_holds_its_last_frame_as_long)
{
    struct task *task;
    int i;

    begin();
    task = place(cold_fan_step, 0.0F, 0.0F, 0.0F); /* of 30 frames */
    for (i = 1; i <= 130; i++) {
        step(task);
        CHECK_FLOAT(drawn_frame, i % 60 > 29 ? 29.0F : (Float)(i % 60));
    }
}

TEST(a_shadow_falls_on_the_clouds)
{
    struct task *task;

    begin();
    task = place(rest_6_step, 0.0F, -1149.0F, 0.0F);
    step(task);
    CHECK_INT(trees, 1);
    task->work->pos.y = -1200.0F;
    step(task);
    CHECK_INT(trees, 3);
    CHECK_PTR(last_tree, sky_deck_models[22].shadow);
    CHECK_NEAR(shadow_alpha, -0.5F, 1e-4F);
    task->work->pos.y = -1340.0F; /* never fainter than this */
    step(task);
    CHECK_INT(trees, 5);
    CHECK_NEAR(shadow_alpha, -0.3F, 1e-4F);
    task->work->pos.y = -1351.0F;
    step(task);
    CHECK_INT(trees, 6);
}

/* ---- the drums ----------------------------------------------------------- */

/* player 0 beside the drum at the middle, moving in by speed */
static void approach(Float x, Float y, Float speed)
{
    hero.pos.x = x;
    hero.pos.y = y;
    hero.pos.z = 0.0F;
    hero_motion.speed.x = speed;
    hero_motion.speed.z = 0.0F;
}

TEST(each_drum_has_its_reach)
{
    static const struct {
        void (*start)(struct task *task);
        Float radius, middle, height;
    } drums[] = {
        {sky_deck_grip_start, 108.0F, 50.0F, 50.0F},
        {hangpole_start, 48.0F, 0.0F, 50.0F},
        {cyl_s_start, 38.0F, 70.0F, 65.0F},
        {tank_h_start, 32.0F, 30.0F, 25.0F},
        {top_0_start, 108.0F, 0.0F, 110.0F},
    };
    struct task *task;
    size_t i;

    for (i = 0; i < sizeof drums / sizeof drums[0]; i++) {
        begin();
        task = place(drums[i].start, 0.0F, 0.0F, 0.0F);
        step(task);
        CHECK_INT(children[0].collision.count, 1);
        approach(drums[i].radius + 1.0F, drums[i].middle, -1.0F);
        step(task);
        CHECK_PTR(hero_state.held, NULL);
        approach(drums[i].radius - 1.0F,
                 drums[i].middle + drums[i].height + 11.0F, -1.0F);
        step(task);
        CHECK_PTR(hero_state.held, NULL);
        approach(drums[i].radius - 1.0F,
                 drums[i].middle - drums[i].height - 9.0F, -1.0F);
        step(task);
        CHECK_PTR(hero_state.held, task);
        CHECK_INT(hero_ang.y, 0xc000); /* facing it */
        CHECK_INT(registered, 3);
    }
}

TEST(player_0_clings_only_moving_in)
{
    struct task *task;

    begin();
    task = place(tank_h_start, 0.0F, 0.0F, 0.0F);
    step(task);
    approach(20.0F, 30.0F, 1.0F);
    step(task);
    CHECK_PTR(hero_state.held, NULL);
    hero_motion.speed.z = 2.0F; /* 63 degrees off straight out */
    step(task);
    CHECK_PTR(hero_state.held, task);
    CHECK(strstr(fight_log, "cling;") != NULL);
    fight_log[0] = 0;
    step(task);
    CHECK_LOG(""); /* once */
}

TEST(let_go_he_jumps_out_and_waits_a_second)
{
    struct task *task;
    int steps;

    begin();
    task = place(tank_h_start, 0.0F, 0.0F, 0.0F);
    step(task);
    approach(20.0F, 30.0F, -1.0F);
    step(task);
    CHECK_PTR(hero_state.held, task);
    CHECK(!threw);
    hero_state.held = NULL;
    step(task);
    CHECK(threw);
    CHECK_NEAR(thrown.x, JUMP_OUT, 1e-3F);
    CHECK_FLOAT(thrown.y, JUMP_UP);
    CHECK_NEAR(thrown.z, 0.0F, 1e-3F);
    CHECK_INT(hero_ang.y, 0x4000); /* his back to it */
    for (steps = 0; hero_state.held == NULL; steps++) {
        step(task);
        CHECK(steps < 200);
    }
    CHECK_INT(steps, LET_GO_WAIT - 1);
    threw = FALSE;
    approach(200.0F, 30.0F, 0.0F); /* taken off it, the same */
    step(task);
    CHECK(threw);
}

TEST(a_turning_drum_carries_him_round)
{
    struct task *task;
    int i;

    begin();
    task = place(cyl_s_start, 0.0F, 0.0F, 0.0F);
    step(task);
    CHECK_INT(task->work->ang.x, CYL_S_TURN);
    approach(30.0F, 70.0F, -1.0F);
    step(task);
    CHECK_PTR(hero_state.held, task);
    for (i = 0; i < 90; i++) {
        step(task);
    }
    CHECK_NEAR(hero.pos.x, 0.0F, 0.3F); /* a quarter turn */
    CHECK_NEAR(hero.pos.z, 30.0F, 0.3F);
    CHECK_FLOAT(hero.pos.y, 70.0F);
    CHECK_INT(task->work->ang.y, 91 * CYL_S_TURN);
    begin();
    task = place(cyl_s_start, 0.0F, 0.0F, 0.0F);
    task->work->ang.z = 500; /* the set's own pace */
    step(task);
    CHECK_INT(task->work->ang.x, 500);
    CHECK_INT(task->work->ang.z, 0);
}

TEST(the_top_goes_with_the_first_block)
{
    struct task *task;

    begin();
    task = place(top_0_start, 0.0F, 0.0F, 0.0F);
    step(task);
    CHECK_FLOAT(children[0].collision.radius, 150.0F);
    step(task);
    CHECK_INT(trees, 1);
    world_land_blocks = 0;
    step(task);
    CHECK_INT(trees, 1);
    CHECK_INT(registered, 1);
}

TEST(a_drum_leaves_and_is_not_solid_after)
{
    struct task *task;

    begin();
    task = place(tank_h_start, 0.0F, 0.0F, 0.0F);
    step(task);
    step(task);
    CHECK_FLOAT(drawn_frame, 1.0F);
    fight_log[0] = 0;
    task->destructor(task);
    CHECK_LOG("remove;free;");
    hero.pos.x = camera.pos.x = 1000.0F;
    registered = 0;
    step(task);
    CHECK_INT(registered, 0);
    CHECK_PTR(task->step, task_destroy);
}

/* ---- ladders, bars and fences -------------------------------------------- */

static struct path *path_of(struct task *task)
{
    return PATH_OWNER(task->work)->path;
}

TEST(a_ladder_has_31_rungs)
{
    struct task *task;
    struct path *path;

    begin();
    act = 1;
    task = place(radder_start, 10.0F, 20.0F, 30.0F);
    step(task);
    path = path_of(task);
    CHECK_INT(path->count, 31);
    CHECK_INT(path->ends, PATH_STOP);
    CHECK_FLOAT(path->length, 90.0F);
    CHECK_PTR(path->step, path_ledge_step);
    CHECK_NEAR(path->points[0].pos.x, 10.0F - 5.45F, 1e-3F);
    CHECK_NEAR(path->points[0].pos.y, 20.0F - 87.05F, 1e-3F);
    CHECK_NEAR(path->points[30].pos.y, 20.0F + 2.95F, 1e-2F);
    CHECK_FLOAT(path->points[30].pos.z, 30.0F);
    CHECK_FLOAT(path->points[7].length, 3.0F);
    CHECK_INT(CHILD(1)->ang.y, 0x4000);
    CHECK_PTR(PATH_VARS(CHILD(1))->path, path);
    CHECK_INT(PATH_VARS(CHILD(1))->stage_act, 0x601);
    step(task);
    CHECK_INT(ledges, 1);
    CHECK_INT(trees, 1);
    task->destructor(task);
    CHECK_LOG("orphans;");
    CHECK_INT(given_back, 2);
}

TEST(a_duct_has_a_ledge_and_a_target)
{
    struct task *task;
    struct path *path;

    begin();
    task = place(duct_start, 0.0F, 0.0F, 0.0F);
    step(task);
    path = path_of(task);
    CHECK_INT(path->count, 2);
    CHECK_FLOAT(path->length, 3.0F);
    CHECK_NEAR(path->points[0].pos.x, 3.0F, 1e-3F); /* on its side */
    CHECK_NEAR(path->points[0].pos.z, -8.0F, 1e-3F);
    CHECK_NEAR(path->points[1].pos.x, 0.0F, 1e-3F);
    CHECK_INT(CHILD(1)->ang.z, 0x4000);
    hero.pos.x = 61.0F;
    step(task);
    CHECK_INT(children[0].collision.flags & COLLISION_TARGET, 0);
    hero.pos.x = 59.0F;
    step(task);
    CHECK_INT(children[0].collision.flags & COLLISION_TARGET, COLLISION_TARGET);
    CHECK_INT(ledges, 2);
    collapsed = TRUE;
    step(task);
    CHECK_FLOAT(task->work->pos.y, -0.9F);
    CHECK_FLOAT(task->work->pos.x, 1.8F);
    CHECK_INT(task->work->ang.z, 32);
    hero.pos.x = camera.pos.x = 1000.0F;
    step(task);
    CHECK_LOG("gone;");
}

TEST(the_bars_have_35_points)
{
    struct task *task;
    struct path *path;

    begin();
    task = place(untei_start, 0.0F, 5.0F, 0.0F);
    step(task);
    path = path_of(task);
    CHECK_INT(path->count, 35);
    CHECK_PTR(path->step, path_hang_step);
    CHECK_FLOAT(path->points[0].pos.z, -99.0F);
    CHECK_FLOAT(path->points[34].pos.z, 105.0F);
    CHECK_FLOAT(path->points[34].pos.y, 5.0F);
    step(task);
    CHECK_INT(hangs, 1);
    CHECK_INT(trees, 1);
    act = 1;
    step(task);
    CHECK_PTR(last_tree, &dat_0ca27350); /* with a part more there */
    CHECK_INT(trees, 3);
}

TEST(each_fence_has_its_length)
{
    static const struct {
        void (*start)(struct task *task);
        int model, count;
        Float from;
    } fences[] = {
        {fence_l_start, 38, 41, -120.0F},
        {fence_m_start, 39, 31, -90.0F},
        {fence_s_start, 40, 18, -54.0F},
    };
    struct task *task;
    struct path *path;
    size_t i;

    for (i = 0; i < sizeof fences / sizeof fences[0]; i++) {
        begin();
        task = place(fences[i].start, 0.0F, 0.0F, 0.0F);
        step(task);
        path = path_of(task);
        CHECK_INT(task->work->submode, fences[i].model);
        CHECK_INT(path->count, fences[i].count);
        CHECK_FLOAT(path->length, (fences[i].count - 1) * 6.0F);
        CHECK_NEAR(path->points[0].pos.x, fences[i].from, 1e-3F);
        CHECK_NEAR(path->points[path->count - 1].pos.x,
                   fences[i].from + path->length, 1e-3F);
        CHECK_FLOAT(path->points[0].pos.y, 8.0F);
        CHECK_INT(path->points[0].ang_z, -0x4000);
    }
}

TEST(a_fence_blocks_until_the_deck_rolls)
{
    static const struct {
        Angle roll;
        Bool blocks;
    } rolls_of[] = {
        {0, TRUE},      {0x2fff, TRUE},  {0x3000, FALSE},
        {0xd001, TRUE}, {0xd000, FALSE}, {0xc0b6, FALSE},
    };
    struct task *task;
    size_t i;

    begin();
    task = place(fence_s_start, 0.0F, 0.0F, 0.0F);
    step(task);
    for (i = 0; i < sizeof rolls_of / sizeof rolls_of[0]; i++) {
        registered = hangs = 0;
        sky_deck_roll = rolls_of[i].roll;
        step(task);
        CHECK_INT(registered, rolls_of[i].blocks);
        CHECK_INT(hangs, !rolls_of[i].blocks);
    }
}

/* ---- the arm ------------------------------------------------------------- */

static struct task *arm_begin(void)
{
    struct task *task;

    begin();
    task = place(hang_a_start, 0.0F, 100.0F, 0.0F);
    step(task);
    hero.pos.x = 0.0F;
    hero.pos.y = 90.0F;
    return task;
}

TEST(the_arm_waits_for_sonic)
{
    struct task *task = arm_begin();
    struct path *path = path_of(task);

    CHECK_INT(path->count, 49);
    CHECK_FLOAT(path->length, 288.0F);
    CHECK_FLOAT(path->points[0].pos.z, 129.0F);
    CHECK_FLOAT(path->points[48].pos.z, 129.0F - 288.0F);
    CHECK_PTR(path->step, path_hang_step);
    hero.pos.z = 100.0F;
    step(task); /* not on it */
    CHECK_INT(task->work->mode, HANG_UP);
    PLAYER_VARS(&hero)->arg.path = path;
    hero.pos.z = -90.0F; /* not far enough along */
    step(task);
    CHECK_INT(task->work->mode, HANG_UP);
    character = CHARACTER_TAILS;
    hero.pos.z = -89.0F;
    step(task);
    CHECK_INT(task->work->mode, HANG_UP);
    CHECK_INT(hangs, 3);
    CHECK_LOG("");
    character = CHARACTER_SONIC;
    step(task);
    CHECK_INT(task->work->mode, HANG_SWING);
    CHECK_LOG("sound a4;sound 57a;");
    CHECK(hang_a_down);
}

TEST(the_arm_swings_down_to_rest)
{
    struct task *task = arm_begin();
    struct path *path = path_of(task);
    int steps, turns = 0;
    Float before;

    PLAYER_VARS(&hero)->arg.path = path;
    hero.pos.z = -50.0F;
    step(task);
    step(task);
    CHECK_INT(task->work->ang.x, 136);
    CHECK_FLOAT(task->work->scl.x, 136.0F - 48.0F);
    CHECK_INT(path->count, 39); /* the far end is let go */
    CHECK_FLOAT(path->length, 228.0F);
    CHECK_INT(hero.submode, PLAYER_MODE_HANG);
    for (steps = 0; task->work->ang.x >= LEDGE_TILT; steps++) {
        step(task);
        CHECK(steps < 1000);
    }
    CHECK_PTR(path->step, path_ledge_step); /* so steep it is a pole */
    CHECK_INT(hero.submode, PLAYER_MODE_LEDGE);
    CHECK_INT(task->work->ang.z, task->work->ang.x);
    for (steps = 0; steps < 2000; steps++) {
        before = task->work->scl.x;
        step(task);
        turns += (before < 0.0F) != (task->work->scl.x < 0.0F);
    }
    CHECK(turns > 4);
    CHECK_NEAR(task->work->ang.x, ARM_REST, 0x100);
    hero.pos.y = 90.0F; /* level by the hinge, it lies flat for him */
    hero.pos.z = 0.0F;
    step(task);
    CHECK_INT(task->work->ang.z, 0);
    CHECK_PTR(path->step, path_hang_step);
}

TEST(the_arm_only_shows_from_far)
{
    struct task *task = arm_begin();

    PLAYER_VARS(&hero)->arg.path = path_of(task);
    hero.pos.z = 200.0F;
    trees = 0;
    step(task);
    CHECK_INT(task->work->mode, HANG_UP);
    CHECK_INT(hangs, 0);
    CHECK_INT(trees, 3);
}

TEST(the_far_bars_open_once_the_arm_is_down)
{
    struct task *task;
    struct path *path;

    begin();
    hang_a_down = TRUE;
    task = place(hang_c_start, 0.0F, 0.0F, 0.0F);
    step(task);
    CHECK(!hang_a_down); /* the arm is up again too */
    path = path_of(task);
    CHECK_INT(path->count, 8);
    CHECK_FLOAT(path->length, 42.0F);
    CHECK_FLOAT(path->points[0].pos.z, -117.0F);
    CHECK_FLOAT(path->points[7].pos.z, -159.0F);
    step(task);
    CHECK_INT(hangs, 0);
    hang_a_down = TRUE;
    step(task);
    CHECK_INT(hangs, 1);
}

TEST(the_editor_lays_no_paths)
{
    static void (*const starts[])(struct task *task) = {
        radder_start, duct_start, untei_start, hang_a_start, hang_c_start,
    };
    size_t i;

    for (i = 0; i < sizeof starts / sizeof starts[0]; i++) {
        begin();
        editing = TRUE;
        step(place(starts[i], 0.0F, 0.0F, 0.0F));
        CHECK_INT(made, 1);
        CHECK_INT(allocated, 0);
    }
}

/* ---- the flaps ----------------------------------------------------------- */

TEST(the_flaps_swing_with_the_deck)
{
    struct task *task;
    int i;

    for (i = 0; i < 2; i++) {
        begin();
        task = place(i ? flap02_start : flap01_start, 0.0F, 0.0F, 0.0F);
        step(task);
        CHECK_INT(task->work->submode, i ? 67 : 66);
        CHECK_INT(lent, 1);
        sky_deck_swing = 0x3000;
        step(task);
        CHECK_INT(task->work->ang.z, 2048);
        CHECK_INT(lent_objects[0].ang[2], 2048);
        CHECK_INT(whirls, 1);
        sky_deck_swing = 0xb000;
        step(task);
        CHECK_INT(lent_objects[0].ang[2], -2048);
        CHECK_FLOAT(task->work->pos.y, 0.0F);
        collapsed = TRUE;
        step(task);
        CHECK_FLOAT(task->work->pos.y, -1.8F);
        CHECK_FLOAT(task->work->pos.x, 0.8F);
    }
}
