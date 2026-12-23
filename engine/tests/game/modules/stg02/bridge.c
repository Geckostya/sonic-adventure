/* modules/stg02/bridge.c: the sections that rise or break by the tornado,
 * the ones it throws, and their pieces' flight */
#include "check.h"

#include "stg02/bridge.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define IT CHILD(0)
#define TASK (&children[0].task)

static NJS_MATRIX stack[16];
static Bool leaves, runs;
static Float away; /* the tornado's distance */
static int trees, draws, dusts, orphaned;
static Float dust_scale;
static NJS_VECTOR dust_speed;
static NJS_OBJECT *last_tree;
static NJS_MODEL *last_model, models[PIECES];
static NJS_POINT3 drawn_at, drawn_side;

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_PTR(task, TASK);
    CHECK_FLOAT(range, 2250000.0F);
    return leaves;
}

Bool windy_tornado_distance(NJS_POINT3 *pos, Float *distance)
{
    CHECK_PTR(pos, &IT->pos);
    if (runs) {
        *distance = away;
    }
    return runs;
}

/* a step of distance along x, and the mark told by its y */
void point_toward(NJS_POINT3 *from, NJS_POINT3 *to, Float distance,
                  NJS_POINT3 *out)
{
    CHECK_PTR(to, &IT->scl);
    out->x = from->x + distance;
    out->y = from->y;
    out->z = from->z;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task = task_create(flags, 2, step);

    CHECK(flags & TASK_MOTION);
    CHECK(step == windy_bridge_piece_start);
    task->parent = parent;
    task->work->ang.x = 7;
    return task;
}

void task_step_children(struct task *task)
{
    int i;

    for (i = 0; i < made; i++) {
        if (children[i].task.parent == task) {
            STEP_CHILD(i);
        }
    }
}

void task_destroy_children(struct task *task)
{
    CHECK_PTR(task, TASK);
    orphaned++;
}

void dust_create(NJS_POINT3 *pos, const NJS_VECTOR *speed, Float scale)
{
    CHECK_PTR(pos, &IT->pos);
    dust_speed = *speed;
    dust_scale = scale;
    dusts++;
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

void draw_model(NJS_MODEL *model)
{
    last_model = model;
    drawn_at = placed(0.0F, 0.0F, 0.0F);
    drawn_side = placed(1.0F, 0.0F, 0.0F);
    draws++;
}

/* a section at 100, 200, 300 of kind and height, the tornado far off */
static void place(void (*step)(struct task *task), Float kind, Float rise)
{
    int i;

    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    leaves = FALSE;
    runs = TRUE;
    away = 1000.0F;
    trees = draws = dusts = orphaned = 0;
    for (i = 0; i < PIECES; i++) {
        windy_bridge_pieces[i]->model = &models[i];
        windy_bridge_pieces[i]->pos[0] = (Float)i;
        windy_bridge_pieces[i]->pos[1] = (Float)(2 * i);
        windy_bridge_pieces[i]->pos[2] = (Float)(3 * i);
    }
    task_create(TASK_WORK, 2, step);
    IT->pos.x = 100.0F;
    IT->pos.y = 200.0F;
    IT->pos.z = 300.0F;
    IT->ang.y = 0x1234;
    IT->scl.x = kind;
    IT->scl.y = rise;
}

static void begin(Float kind, Float rise)
{
    place(windy_bridge_start, kind, rise);
    STEP_CHILD(0);
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* the 18 pieces of what broke at a place */
static void check_pieces(Float x, Float y, Float z, Angle ang, Bool thrown)
{
    int i;

    CHECK_INT(made, 1 + PIECES);
    for (i = 0; i < PIECES; i++) {
        struct task_work *piece = CHILD(1 + i);

        CHECK_PTR(children[1 + i].task.parent, TASK);
        CHECK_PTR(PIECE(piece)->node, windy_bridge_pieces[i]);
        CHECK_FLOAT(piece->pos.x, x + (Float)i);
        CHECK_FLOAT(piece->pos.y, y + (Float)(2 * i));
        CHECK_FLOAT(piece->pos.z, z + (Float)(3 * i));
        CHECK_INT(piece->ang.y, ang);
        CHECK_INT(PIECE(piece)->thrown[0], thrown);
    }
    CHECK_FLOAT(dust_scale, 13.0F);
    CHECK_FLOAT(dust_speed.y, 1.0F);
}

/* ---- the sections -------------------------------------------------------- */

TEST(a_section_draws_its_kind)
{
    static const struct {
        Float kind;
        NJS_OBJECT *object;
    } cases[] = {{0.0F, &windy_bridge_object},
                 {1.9F, &windy_bridge_object_1},
                 {2.0F, &windy_bridge_object_2},
                 {3.0F, &windy_bridge_object_3},
                 {4.0F, &windy_bridge_object}};
    int i;

    for (i = 0; i < 5; i++) {
        begin(cases[i].kind, 0.0F);
        IT->ang.y = 0;
        IT->ang.z = 0x4000;
        run(1);
        CHECK_INT(trees, 1);
        CHECK_PTR(last_tree, cases[i].object);
        CHECK_AT(drawn_at, 100.0F, 200.0F, 300.0F);
        CHECK_AT(drawn_side, 100.0F, 201.0F, 300.0F);
        TASK->draw(TASK);
        CHECK_INT(trees, 2);
    }
    IT->ang.x = IT->ang.y = 0x4000; /* y first, then x, then z */
    IT->ang.z = 0;
    TASK->draw(TASK);
    CHECK_AT(drawn_side, 100.0F, 201.0F, 300.0F);
    TASK->destructor(TASK);
    CHECK_INT(orphaned, 1);
}

TEST(a_standing_section_breaks_with_the_tornado_near)
{
    static const struct {
        Bool runs;
        Float away;
        int dusts;
        Bool breaks;
    } cases[] = {{TRUE, 190.0F, 0, FALSE},
                 {TRUE, 189.0F, 1, TRUE},
                 {TRUE, 95.0F, 1, TRUE},
                 {TRUE, 94.0F, 2, TRUE},
                 {FALSE, 94.0F, 0, FALSE}};
    int i;

    for (i = 0; i < 5; i++) {
        begin(0.0F, 0.0F);
        runs = cases[i].runs;
        away = cases[i].away;
        run(1);
        CHECK_INT(IT->mode, cases[i].breaks ? BRIDGE_BROKEN : BRIDGE_WAIT);
        CHECK_INT(dusts, cases[i].dusts);
        CHECK_INT(trees, 1);
        if (cases[i].breaks) {
            check_pieces(100.0F, 200.0F, 300.0F, 0x1234, FALSE);
        }
    }
    begin(0.0F, 0.0F);
    away = 10.0F;
    leaves = TRUE;
    run(1);
    CHECK_INT(made, 1);
    CHECK_INT(trees, 0);
}

TEST(a_standing_section_shakes_dust_out_every_21_steps)
{
    begin(0.0F, 0.0F);
    away = 200.0F;
    run(30);
    CHECK_INT(IT->tick, 0);
    away = 199.0F;
    run(20);
    CHECK_INT(dusts, 0);
    run(1);
    CHECK_INT(dusts, 1);
    CHECK_FLOAT(dust_scale, 18.0F);
    CHECK_FLOAT(dust_speed.x, 5.0F);
    CHECK_FLOAT(dust_speed.y, 4.0F);
    CHECK_FLOAT(dust_speed.z, 2.0F);
    run(21);
    CHECK_INT(dusts, 2);
}

TEST(a_broken_section_runs_its_pieces_for_600_steps)
{
    begin(0.0F, 0.0F);
    away = 100.0F;
    run(1);
    CHECK_INT(draws, 0);
    run(1);
    CHECK_INT(draws, PIECES);
    run(599);
    CHECK_INT(IT->mode, BRIDGE_BROKEN);
    CHECK_INT(orphaned, 0);
    run(1);
    CHECK_INT(IT->mode, BRIDGE_DONE);
    CHECK_INT(orphaned, 1);
    run(1);
    CHECK_INT(orphaned, 1);
    CHECK_INT(trees, 1); /* only the step that broke it */
}

TEST(a_rising_section_turns_outward_and_breaks)
{
    Float heading = 0.0F, x = 100.0F, z = 300.0F;
    int i;

    begin(0.0F, -1.0F);
    away = 190.0F;
    run(1);
    CHECK_INT(IT->submode, RISE_START);
    away = 189.0F;
    run(1);
    CHECK_INT(IT->submode, RISE_UP);
    CHECK_FLOAT(IT->pos.y, 200.0F);
    away = 1000.0F; /* it goes on however far the tornado */
    for (i = 0; i < 120; i++) {
        Float radius = 0.2F + (0.015F * (Float)(i + 1));

        run(1);
        heading += 0.07F + (0.01F * (Float)i);
        x += sinf(heading * 3.1415927F / 180.0F) * radius;
        z += cosf(heading * 3.1415927F / 180.0F) * radius;
        CHECK_NEAR(BRIDGE(IT)->heading, heading, 1e-2F);
        CHECK_NEAR(IT->pos.x, x, 0.1F);
        CHECK_NEAR(IT->pos.z, z, 0.1F);
    }
    CHECK_NEAR(IT->pos.y, 200.0F + (120.0F * 0.14F), 1e-2F);
    CHECK_INT(IT->ang.x, 120 * 63);
    CHECK_INT(made, 1);
    CHECK_INT(dusts, 0);
    run(1);
    CHECK_INT(IT->mode, BRIDGE_BROKEN);
    CHECK_INT(IT->timer, 0);
    CHECK_INT(dusts, 1);
    check_pieces(IT->pos.x, IT->pos.y, IT->pos.z, 0x1234, FALSE);
}

TEST(a_rising_section_puffs_dust_only_with_the_tornado_on_it)
{
    begin(0.0F, -1.0F);
    away = 94.0F;
    run(10);
    CHECK_INT(dusts, 10);
    CHECK_FLOAT(dust_scale, 10.0F);
    CHECK_FLOAT(dust_speed.y, 1.0F);
    away = 96.0F;
    run(30);
    CHECK_INT(dusts, 10);
    CHECK_INT(IT->tick, 0); /* nothing counts it for a rising one */
    IT->tick = 6;
    run(1);
    CHECK_INT(dusts, 11);
    CHECK_INT(IT->tick, 0);
}

/* ---- the thrown section -------------------------------------------------- */

TEST(a_thrown_section_flies_at_its_mark)
{
    int still;

    for (still = 0; still < 2; still++) {
        place(windy_bridge_debris_step, 5000.0F, 210.0F);
        roll_all(0.25F);
        IT->scl.z = 300.0F;
        IT->ang.y = 0;
        DEBRIS(IT)->still = (Sint8)still;
        DEBRIS(IT)->reach = 50.0F;
        run(1);
        CHECK_NEAR(DEBRIS(IT)->speed, 1.25F, 1e-4F);
        CHECK_INT(trees, 0);
        run(2);
        CHECK_NEAR(IT->pos.x, 100.0F + 1.262F + 1.274F, 1e-3F);
        CHECK_NEAR(IT->scl.y, still ? 210.0F : 211.7F, 1e-3F);
        CHECK_INT(IT->ang.x, 510);
        CHECK_INT(IT->ang.y, 510);
        CHECK_INT(trees, 2);
        CHECK_PTR(last_tree, &windy_bridge_object);
        CHECK_NEAR(drawn_at.x, IT->pos.x, 1e-3F); /* before it turns */
        CHECK_INT(IT->mode, DEBRIS_FLY);
    }
}

TEST(a_thrown_section_breaks_near_its_mark)
{
    place(windy_bridge_debris_step, 153.0F, 200.0F);
    roll_all(0.0F);
    IT->scl.z = 300.0F;
    DEBRIS(IT)->still = TRUE;
    DEBRIS(IT)->reach = 51.0F;
    run(2);
    CHECK_INT(IT->mode, DEBRIS_FLY); /* 51.988 off */
    run(1);
    CHECK_INT(IT->mode, DEBRIS_BROKEN);
    CHECK_INT(IT->timer, 0);
    CHECK_AT(IT->scl, 1.0F, 0.0F, 0.0F);
    check_pieces(IT->pos.x, 200.0F, 300.0F, 0x1234 + 510, TRUE);
    run(250);
    CHECK_INT(IT->mode, DEBRIS_BROKEN);
    CHECK_INT(draws, 250 * PIECES);
    run(1);
    CHECK_INT(IT->mode, DEBRIS_DONE);
    CHECK_INT(draws, 250 * PIECES);
    CHECK_INT(orphaned, 0);
    run(1);
    CHECK_INT(orphaned, 1);
}

TEST(a_section_breaks_at_a_point)
{
    static NJS_POINT3 pos = {10.0F, 20.0F, 30.0F};
    int thrown;

    for (thrown = 0; thrown < 2; thrown++) {
        begin(0.0F, 0.0F);
        windy_bridge_break_at(&pos, thrown, TASK);
        check_pieces(10.0F, 20.0F, 30.0F, 0, thrown);
        CHECK_INT(dusts, 1);
    }
}

/* ---- the pieces ---------------------------------------------------------- */

#define FIRST CHILD(1)
#define MOTION PIECE_MOTION(&children[1].task)

/* a section's first piece, not yet stepped */
static void begin_piece(Bool thrown)
{
    static NJS_POINT3 pos = {10.0F, 20.0F, 30.0F};

    begin(0.0F, 0.0F);
    IT->scl.x = 0.5F;
    IT->scl.z = -0.5F;
    windy_bridge_break_at(&pos, thrown, TASK);
}

static void step_piece(int count)
{
    while (count-- > 0) {
        STEP_CHILD(1);
    }
}

TEST(a_piece_waits_or_flies_by_chance)
{
    static const struct {
        Float roll;
        int mode, timer;
    } cases[] = {{0.0F, PIECE_WAIT, 5},
                 {0.59F, PIECE_WAIT, 5},
                 {0.61F, PIECE_FLY, 0},
                 {0.8F, PIECE_FLY, 0},
                 {0.99F, PIECE_FLY, 0}};
    int i;

    for (i = 0; i < 5; i++) {
        begin_piece(FALSE);
        roll_all(cases[i].roll);
        step_piece(1);
        CHECK_INT(FIRST->mode, cases[i].mode);
        CHECK_INT(FIRST->timer, cases[i].timer);
        CHECK_INT(draws, 1);
        CHECK_PTR(last_model, &models[0]);
    }
}

TEST(a_piece_takes_its_speed_and_spins_by_chance)
{
    int thrown;

    for (thrown = 0; thrown < 2; thrown++) {
        begin_piece(thrown);
        rolls[1] = 0.25F;
        rolls[2] = 0.5F;
        rolls[3] = 0.75F;
        rolls[4] = 0.75F;
        rolls[5] = 0.25F;
        step_piece(1);
        CHECK_NEAR(MOTION->speed.x, thrown ? 0.125F : 0.5F, 1e-3F);
        CHECK_NEAR(MOTION->speed.y, thrown ? 1.0F : 3.25F, 1e-3F);
        CHECK_NEAR(MOTION->speed.z, thrown ? -0.375F : 1.5F, 1e-3F);
        CHECK_NEAR(MOTION->spin_y, 450.0F, 1.0F);
        CHECK_NEAR(MOTION->spin_x, -750.0F, 1.0F);
        children[1].task.destructor(&children[1].task);
    }
}

TEST(a_waiting_piece_counts_down_but_a_thrown_one_waits_a_step)
{
    begin_piece(FALSE);
    step_piece(5);
    CHECK_INT(FIRST->mode, PIECE_WAIT);
    CHECK_INT(FIRST->timer, 1);
    step_piece(1);
    CHECK_INT(FIRST->mode, PIECE_FLY);
    CHECK_FLOAT(FIRST->pos.x, 10.0F);
    CHECK_INT(draws, 6);
    begin_piece(TRUE);
    step_piece(2);
    CHECK_INT(FIRST->mode, PIECE_FLY);
    CHECK_INT(FIRST->timer, 0);
}

/* set a piece to a mode with a speed and spins */
static void set_piece(int mode, Bool thrown, Float vy)
{
    begin_piece(thrown);
    step_piece(1);
    FIRST->mode = (Sint8)mode;
    FIRST->timer = 0;
    FIRST->ang.x = FIRST->ang.y = 0;
    MOTION->speed.x = 1.0F;
    MOTION->speed.y = vy;
    MOTION->speed.z = -2.0F;
    MOTION->spin_x = 100;
    MOTION->spin_y = -200;
}

TEST(a_piece_flies_until_it_would_fall)
{
    int thrown;

    for (thrown = 0; thrown < 2; thrown++) {
        Float pace = thrown ? 3.0F : 1.0F;

        set_piece(PIECE_FLY, thrown, 0.15F);
        step_piece(1);
        CHECK_AT(FIRST->pos, 10.0F + pace, 20.0F + (0.15F * pace),
                 30.0F - (2.0F * pace));
        CHECK_NEAR(MOTION->speed.y, 0.05F, 1e-5F);
        CHECK_INT(FIRST->ang.x, 100);
        CHECK_INT(FIRST->ang.y, -200);
        CHECK_INT(FIRST->mode, PIECE_FLY);
        step_piece(1);
        CHECK_NEAR(MOTION->speed.y, -0.05F, 1e-5F);
        CHECK_INT(FIRST->mode, thrown ? PIECE_FALL : PIECE_CIRCLE);
        if (!thrown) {
            CHECK_FLOAT(PIECE(FIRST)->heading, 90.0F);
        }
    }
}

TEST(a_thrown_piece_falls_at_a_limit)
{
    set_piece(PIECE_FALL, TRUE, 0.1F);
    step_piece(1);
    CHECK_NEAR(MOTION->speed.y, -0.04F, 1e-5F);
    CHECK_AT(FIRST->pos, 12.0F, 19.72F, 26.0F);
    step_piece(1);
    CHECK_FLOAT(MOTION->speed.y, -0.12F);
    CHECK_AT(FIRST->pos, 14.0F, 18.88F, 22.0F);
    step_piece(300);
    CHECK_FLOAT(MOTION->speed.y, -0.12F);
    CHECK_INT(FIRST->timer, 302);
    CHECK_INT(FIRST->ang.x, 30200);
    CHECK_INT(FIRST->mode, PIECE_FALL);
}

TEST(any_other_piece_circles_and_goes)
{
    int drawn;

    set_piece(PIECE_CIRCLE, FALSE, 0.0F);
    PIECE(FIRST)->heading = 87.0F;
    step_piece(1);
    CHECK_FLOAT(PIECE(FIRST)->heading, 90.0F);
    CHECK_AT(FIRST->pos, 13.4F, 20.1F, 30.0F);
    step_piece(30);
    CHECK_FLOAT(PIECE(FIRST)->heading, 180.0F);
    step_piece(90); /* a whole turn from the first step's end */
    CHECK_NEAR(FIRST->pos.x, 13.4F, 0.1F + 3.4F);
    CHECK_NEAR(FIRST->pos.y, 32.1F, 1e-2F);
    step_piece(104);
    CHECK_INT(FIRST->timer, 225);
    CHECK_INT(FIRST->mode, PIECE_CIRCLE);
    drawn = draws;
    step_piece(1);
    CHECK_INT(FIRST->mode, PIECE_DONE);
    CHECK_INT(draws, drawn + 1);
    CHECK(children[1].task.draw != NULL);
    step_piece(1);
    CHECK(children[1].task.draw == NULL);
    CHECK_INT(draws, drawn + 1);
}

TEST(a_piece_draws_turned_about_x_and_y)
{
    set_piece(PIECE_FLY, FALSE, 1.0F);
    FIRST->ang.y = 0x4000;
    children[1].task.draw(&children[1].task);
    CHECK_AT(drawn_at, 10.0F, 20.0F, 30.0F);
    CHECK_AT(drawn_side, 10.0F, 20.0F, 29.0F);
    FIRST->ang.x = 0x4000;
    children[1].task.draw(&children[1].task);
    CHECK_AT(drawn_side, 10.0F, 21.0F, 30.0F);
}
