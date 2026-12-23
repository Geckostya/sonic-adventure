/* modules/stg04/platform.c: the platform that sinks under a rider, the one
 * that stands, and the one that flies to and fro */
#include "check.h"

#include "stg04/platform.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

#define IT CHILD(0)
#define TASK (&children[0].task)

static NJS_MATRIX stack[16];
static struct task_force forces[2];
static struct fly_travel travel;
static NJS_OBJECT copy, inner, next;
static NJS_MODEL model;
static NJS_MOTION fly_motion;
static struct task_work hero;
static struct task hero_task;
static struct collision_work touch;
static struct player hero_state;
static Bool editing, leaves, near;
static int added, removed, freed, prints, targets, trees, actions, starts;
static Float asked_radius, target_radius, last_frame;
static NJS_POINT3 target, drawn_at, drawn_side;
static NJS_OBJECT *last_tree;
static const char *type_text;

Bool placement_try_leave(struct task *task)
{
    CHECK_PTR(task, TASK);
    return leaves;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, TASK);
    return editing;
}

NJS_OBJECT *world_object_alloc(void)
{
    memset(&copy, 0x55, sizeof copy);
    return &copy;
}

void world_object_free(NJS_OBJECT *object)
{
    CHECK_PTR(object, &copy);
    freed++;
}

void world_add(Sint32 flags, struct task *task, NJS_OBJECT *object)
{
    CHECK_INT((int)flags, WORLD_LARGE | WORLD_TURNED | WORLD_MOVES);
    CHECK_PTR(task, TASK);
    CHECK_PTR(object, &copy);
    added++;
}

void world_remove(struct task *task, NJS_OBJECT *object)
{
    CHECK_PTR(task, TASK);
    CHECK_PTR(object, &copy);
    removed++;
}

struct player *player_get(Uint8 number)
{
    CHECK_INT(number, 1);
    return &hero_state;
}

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    CHECK_PTR(pos, &IT->pos);
    asked_radius = radius;
    return near;
}

void player_add_target(Float x, Float y, Float z, Float radius)
{
    target.x = x;
    target.y = y;
    target.z = z;
    target_radius = radius;
    targets++;
}

Bool model_start_world(struct task *task)
{
    CHECK_PTR(WORLD_MODEL(task->work)->model, &platform_object);
    starts++;
    return TRUE;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

void draw_tree(NJS_OBJECT *object)
{
    last_tree = object;
    drawn_at = placed(0.0F, 0.0F, 0.0F);
    drawn_side = placed(1.0F, 0.0F, 0.0F);
    trees++;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    CHECK_PTR(action, &platform_fly_action);
    last_frame = frame;
    drawn_at = placed(0.0F, 0.0F, 0.0F);
    drawn_side = placed(1.0F, 0.0F, 0.0F);
    actions++;
}

void njPrintC(Int loc, const char *text)
{
    if (loc == NJM_LOCATION(25, EDITOR_ROW_SCL_X)) {
        type_text = text;
    }
    prints++;
}

/* a platform at 100, 200, 300, its scale as the set editor gives it, and
 * player 1 who stands on the land with a gravity of 0.5 */
static void place(void (*step)(struct task *task), Float x, Float y, Float z)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(forces, 0x33, sizeof forces);
    memset(&travel, 0, sizeof travel);
    memset(&hero, 0, sizeof hero);
    memset(&hero_task, 0, sizeof hero_task);
    memset(&hero_state, 0, sizeof hero_state);
    memset(&touch, 0, sizeof touch);
    hero_task.work = &hero;
    touch.owner = &hero_task;
    touch.kind = COLLISION_PLAYER;
    PLAYER_VARS(&hero)->player = 1;
    hero.flags = PLAYER_ON_LAND;
    hero_state.consts.gravity = 0.5F;
    player_work[0] = NULL;
    player_work[1] = &hero;
    platform_sink_object.model = platform_fly_object.model = &model;
    platform_sink_object.child = platform_fly_object.child = &inner;
    platform_sink_object.sibling = platform_fly_object.sibling = &next;
    platform_sink_object.evalflags = platform_fly_object.evalflags = 0x17;
    platform_fly_action.motion = &fly_motion;
    fly_motion.nbFrame = 3;
    editing = leaves = FALSE;
    near = TRUE;
    edit_mode = 0;
    added = removed = freed = prints = targets = trees = actions = starts = 0;
    task_create(TASK_WORK, 2, step);
    TASK->force = forces;
    TASK->extra = &travel;
    IT->pos.x = 100.0F;
    IT->pos.y = 200.0F;
    IT->pos.z = 300.0F;
    IT->scl.x = x;
    IT->scl.y = y;
    IT->scl.z = z;
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* the copy in the world stands at the platform */
static void check_copy(Angle y)
{
    CHECK_INT(added, 1);
    CHECK_FLOAT(copy.pos[0], IT->pos.x);
    CHECK_FLOAT(copy.pos[1], IT->pos.y);
    CHECK_FLOAT(copy.pos[2], IT->pos.z);
    CHECK_FLOAT(copy.scl[0], 1.0F);
    CHECK_FLOAT(copy.scl[1], 1.0F);
    CHECK_FLOAT(copy.scl[2], 1.0F);
    CHECK_INT(copy.ang[0], 0);
    CHECK_INT(copy.ang[1], y);
    CHECK_INT(copy.ang[2], 0);
    CHECK_INT((int)copy.evalflags, 0x17);
    CHECK_PTR(copy.model, &model);
    CHECK_PTR(copy.child, &inner);
    CHECK_PTR(copy.sibling, &next);
}

/* ---- the sinking platform ------------------------------------------------ */

TEST(a_sinking_platform_starts)
{
    static const Float speeds[3] = {0.5F, -0.5F, 0.0F};
    int i;

    for (i = 0; i < 3; i++) {
        place(platform_sink_step, speeds[i], 7.0F, 8.0F);
        IT->ang.x = IT->ang.z = 9;
        IT->ang.y = 0x1234;
        run(1);
        check_copy(0x1234);
        CHECK_INT(IT->ang.x, 0);
        CHECK_INT(IT->ang.z, 0);
        CHECK_INT(IT->mode, i < 2 ? SINK_RUN : SINK_STILL);
        CHECK_FLOAT(IT->scl.x, i < 2 ? 0.5F : 0.0F);
        CHECK_FLOAT(IT->scl.y, i < 2 ? 200.0F : 7.0F);
        CHECK_FLOAT(IT->scl.z, i < 2 ? 0.5F : 8.0F);
        CHECK_INT(children[0].collision.count, i < 2);
        if (i < 2) {
            CHECK_FLOAT(children[0].collision.radius, 28.28F);
        }
        CHECK_INT(targets, 0);
        run(1);
        CHECK_INT(targets, 1);
        CHECK_INT(registered, i < 2);
        CHECK_INT(trees, 1);
        CHECK_PTR(last_tree, &copy);
    }
}

TEST(a_rider_sinks_it_less_each_step)
{
    place(platform_sink_step, 2.0F, 0.0F, 0.0F);
    run(1);
    children[0].collision.flags = COLLISION_HIT;
    children[0].collision.hit = &touch;
    run(1);
    CHECK_NEAR(forces[0].speed.y, -1.0F, 1e-6F);
    CHECK_NEAR(forces[1].speed.y, -1.0F, 1e-6F);
    CHECK_NEAR(IT->pos.y, 199.0F, 1e-4F);
    CHECK_NEAR(IT->scl.x, 1.9F, 1e-6F);
    CHECK_FLOAT(copy.pos[1], IT->pos.y);
    CHECK_FLOAT(target.y, IT->pos.y);
    run(1);
    CHECK_NEAR(IT->pos.y, 198.05F, 1e-4F);
    CHECK_NEAR(IT->scl.x, 1.805F, 1e-6F);
}

TEST(a_player_in_the_air_or_another_touch_keeps_it)
{
    place(platform_sink_step, 2.0F, 0.0F, 0.0F);
    run(1);
    children[0].collision.flags = COLLISION_HIT;
    children[0].collision.hit = &touch;
    run(1);
    hero.flags = 0; /* a jump: it neither sinks nor rises */
    run(1);
    CHECK_NEAR(IT->pos.y, 199.0F, 1e-4F);
    CHECK_NEAR(forces[1].speed.y, -1.0F, 1e-6F);
    hero.flags = PLAYER_ON_LAND;
    touch.kind = COLLISION_WALL;
    run(1); /* as when left alone */
    CHECK_NEAR(IT->pos.y, 199.1F, 1e-4F);
    CHECK_FLOAT(forces[1].speed.y, 0.0F);
}

TEST(it_rises_back_and_takes_its_speed_again)
{
    place(platform_sink_step, 2.0F, 0.0F, 0.0F);
    run(1);
    IT->pos.y = 199.75F;
    IT->scl.x = 1.0F;
    run(3);
    CHECK_NEAR(IT->pos.y, 200.05F, 1e-4F); /* a little past its place */
    CHECK_FLOAT(IT->scl.x, 1.0F);
    run(1);
    CHECK_NEAR(IT->pos.y, 200.05F, 1e-4F);
    CHECK_FLOAT(IT->scl.x, 2.0F);
}

TEST(the_world_tests_it_only_with_a_player_near)
{
    static void (*const steps[2])(struct task *task) = {platform_sink_step,
                                                        platform_fly_step};
    int i, still;

    for (i = 0; i < 2; i++) {
        for (still = 0; still < 2; still++) {
            Float scale = still ? 0.0F : 1.0F;

            place(steps[i], scale, scale, scale);
            run(2);
            CHECK_FLOAT(asked_radius, i ? 97.78F : 48.28F);
            CHECK_FLOAT(target_radius, i ? 77.78F : 28.28F);
            CHECK(IT->flags & WORLD_TESTED);
            near = FALSE;
            run(1);
            CHECK(!(IT->flags & WORLD_TESTED));
        }
    }
}

TEST(a_platform_ends)
{
    place(platform_sink_step, 1.0F, 0.0F, 0.0F);
    run(1);
    TASK->destructor(TASK);
    CHECK_INT(removed, 1);
    CHECK_INT(freed, 1);
    CHECK_INT(killed, 1);
    place(platform_fly_step, 1.0F, 1.0F, 1.0F);
    run(1);
    WORLD_MODEL(IT)->world = NULL;
    TASK->destructor(TASK);
    CHECK_INT(removed, 0);
    CHECK_INT(killed, 1);
}

TEST(it_leaves)
{
    place(platform_sink_step, 1.0F, 0.0F, 0.0F);
    leaves = TRUE;
    run(1);
    CHECK_INT(added, 0);
    place(platform_fly_step, 1.0F, 1.0F, 1.0F);
    leaves = TRUE;
    run(1);
    CHECK_INT(added, 0);
}

/* ---- the editor ---------------------------------------------------------- */

TEST(the_editor_shows_each_platform)
{
    place(platform_sink_step, 1.0F, 0.0F, 0.0F);
    edit_mode = 1;
    IT->ang.y = 0x4000;
    run(1);
    CHECK_INT(trees, 1);
    CHECK_PTR(last_tree, &platform_sink_object);
    CHECK_AT(drawn_at, 100.0F, 200.0F, 300.0F);
    CHECK_AT(drawn_side, 100.0F, 200.0F, 299.0F);
    CHECK_INT(prints, 0);
    editing = TRUE;
    run(1);
    CHECK_INT(prints, 6);
    CHECK_INT(added, 0);
    place(platform_step, 1.0F, 0.0F, 0.0F);
    run(1);
    CHECK_INT(starts, 1);
    CHECK_INT(prints, 0);
    editing = TRUE;
    run(1);
    CHECK_INT(prints, 6);
}

TEST(the_editor_names_the_flying_platforms_type)
{
    static const struct {
        Float type;
        const char *text;
    } cases[] = {{10.1F, "MOVE Y: U - D"},
                 {10.0F, "MOVE Z: F - B"},
                 {0.1F, "MOVE Z: F - B"},
                 {0.0F, "MOVE X: L - R"},
                 {-3.0F, "MOVE X: L - R"}};
    int i;

    for (i = 0; i < 5; i++) {
        place(platform_fly_step, cases[i].type, 0.0F, 0.0F);
        edit_mode = 1;
        run(1);
        CHECK_INT(actions, 1);
        CHECK_INT(prints, 0);
        editing = TRUE;
        run(1);
        CHECK_INT(prints, 7);
        CHECK_STR(type_text, cases[i].text);
        CHECK_INT(IT->mode, FLY_INIT);
    }
}

/* ---- the flying platform ------------------------------------------------- */

TEST(it_flies_the_way_its_type_and_range_pick)
{
    static const struct {
        Float type, range;
        Angle ang;
        int way;
        NJS_VECTOR speed;
    } cases[] = {{11.0F, 5.0F, 0, FLY_UP, {0.0F, 3.0F, 0.0F}},
                 {11.0F, -5.0F, 0x4000, FLY_DOWN, {0.0F, -3.0F, 0.0F}},
                 {10.0F, 5.0F, 0, FLY_Z_FORTH, {0.0F, 0.0F, 3.0F}},
                 {1.0F, -5.0F, 0, FLY_Z_BACK, {0.0F, 0.0F, -3.0F}},
                 {1.0F, 5.0F, 0x4000, FLY_Z_FORTH, {3.0F, 0.0F, 0.0F}},
                 {0.0F, 5.0F, 0, FLY_X_BACK, {-3.0F, 0.0F, 0.0F}},
                 {-1.0F, -5.0F, 0, FLY_X_FORTH, {3.0F, 0.0F, 0.0F}},
                 {-1.0F, -5.0F, 0x4000, FLY_X_FORTH, {0.0F, 0.0F, -3.0F}},
                 {0.0F, 5.0F, 0x4000, FLY_X_BACK, {0.0F, 0.0F, 3.0F}}};
    int i;

    for (i = 0; i < 9; i++) {
        place(platform_fly_step, cases[i].type, cases[i].range, 2.0F);
        IT->ang.y = cases[i].ang;
        IT->ang.x = IT->ang.z = 5;
        run(1);
        check_copy(cases[i].ang);
        CHECK_INT(IT->mode, FLY_MOVE);
        CHECK_INT(IT->submode, cases[i].way);
        CHECK_INT(IT->ang.x, 0);
        CHECK_INT(IT->ang.z, 0);
        CHECK_AT(forces[0].speed, cases[i].speed.x, cases[i].speed.y,
                 cases[i].speed.z);
        CHECK_FLOAT(travel.range, 5.0F);
        CHECK_FLOAT(IT->scl.x, 100.0F); /* its place */
        CHECK_FLOAT(IT->scl.y, 200.0F);
        CHECK_FLOAT(IT->scl.z, 300.0F);
        run(1);
        CHECK_AT(IT->pos, 100.0F + cases[i].speed.x, 200.0F + cases[i].speed.y,
                 300.0F + cases[i].speed.z);
        CHECK_FLOAT(copy.pos[1], IT->pos.y);
        CHECK_FLOAT(target.x, IT->pos.x);
        CHECK_FLOAT(forces[1].speed.y, forces[0].speed.y);
    }
}

TEST(it_turns_about_past_its_range)
{
    static const struct {
        Float type, range;
        int first, second;
    } cases[] = {{11.0F, 5.0F, FLY_UP, FLY_DOWN},
                 {11.0F, -5.0F, FLY_DOWN, FLY_UP},
                 {1.0F, 5.0F, FLY_Z_FORTH, FLY_Z_BACK},
                 {1.0F, -5.0F, FLY_Z_BACK, FLY_Z_FORTH},
                 {0.0F, 5.0F, FLY_X_BACK, FLY_X_FORTH},
                 {0.0F, -5.0F, FLY_X_FORTH, FLY_X_BACK}};
    int i, step;

    for (i = 0; i < 6; i++) {
        place(platform_fly_step, cases[i].type, cases[i].range, 1.0F);
        run(1);
        run(2);
        CHECK_INT(IT->submode, cases[i].first); /* 4 off */
        run(1);
        CHECK_INT(IT->submode, cases[i].second); /* 6 off */
        CHECK_NEAR(njDistanceP2P(&IT->pos, &IT->scl), 6.0F, 1e-3F);
        for (step = 0; step < 5; step++) {
            run(1);
            CHECK_INT(IT->submode, cases[i].second);
        }
        CHECK_NEAR(njDistanceP2P(&IT->pos, &IT->scl), 4.0F, 1e-3F);
        run(1);
        CHECK_INT(IT->submode, cases[i].first);
        run(1);
        CHECK_NEAR(njDistanceP2P(&IT->pos, &IT->scl), 4.0F, 1e-3F);
    }
}

TEST(without_a_range_or_a_speed_it_stands)
{
    static const Float scales[3][3] = {
        {11.0F, 0.0F, 2.0F}, {11.0F, 5.0F, -1.0F}, {0.0F, 5.0F, -1.0F}};
    int i;

    for (i = 0; i < 3; i++) {
        place(platform_fly_step, scales[i][0], scales[i][1], scales[i][2]);
        run(3);
        CHECK_INT(IT->mode, FLY_STILL);
        CHECK_AT(IT->pos, 100.0F, 200.0F, 300.0F);
        CHECK_INT(targets, 2);
        CHECK_NEAR(forces[1].speed.y, 0.0F, 1e-6F);
        CHECK_INT(actions, 2);
    }
    IT->mode = FLY_STOPPED;
    run(1);
    CHECK_INT(targets, 2);
}

TEST(it_plays_its_action_over_and_over)
{
    int i;

    place(platform_fly_step, 0.0F, 0.0F, 0.0F);
    IT->ang.y = 0x4000;
    FLY(IT)->frame = 0.0F;
    run(1);
    for (i = 0; i < 7; i++) {
        run(1);
        CHECK_FLOAT(last_frame, (Float)(i % 3));
    }
    CHECK_AT(drawn_at, 100.0F, 200.0F, 300.0F);
    CHECK_AT(drawn_side, 100.0F, 200.0F, 299.0F);
    TASK->draw(TASK);
    CHECK_FLOAT(FLY(IT)->frame, 1.0F);
}
