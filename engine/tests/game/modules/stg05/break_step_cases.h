/* the breaking steps' cases, for O BREAKSTEP and O BREAKSTEP2, whose code is
 * the same but for its names. define BS(name) as the module's name for name,
 * and include this after the module */

#include <ninja.h>
#include <string.h>

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define RUN_TASK 1
#define BLOCK_CHILD(i) (2 + (i)) /* of the only run */
#define B(i) CHILD(BLOCK_CHILD(i))
#define FALL(i) (BLOCK(B(i))->fall)
#define SETUP(i, at) ((Sint8)BLOCK(B(i))->setup[at])
#define ROOMS 256
#define KEPT_20 0.667608F /* 0.98 to the 20th */

static NJS_MATRIX stack[16];
static union room {
    void *pointer;
    char bytes[1600];
} rooms[ROOMS];
static int rooms_lent, freed, prints, noises, dusts, orphans, pictures;
static int no_room_from;
static Bool editing, leaving, hidden;
static NJS_POINT3 dust_at;
static NJS_VECTOR dust_speed;
static NJS_POINT3 pictured, pictured_side, pictured_up;
static NJS_MODEL *pictured_model;

struct task *task_create_children(struct task_spec *spec, struct task *parent)
{
    struct task *task = task_create(spec->create, 3, spec->step);

    CHECK_PTR(spec[1].step, NULL);
    task->parent = parent;
    task->work->pos = parent->work->pos;
    task->work->pos.x += spec->pos.x;
    task->work->pos.y += spec->pos.y;
    task->work->pos.z += spec->pos.z;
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
    int i;

    for (i = 0; i < made; i++) {
        if (children[i].task.parent == task) {
            children[i].task.parent = NULL;
            orphans++;
        }
    }
}

void *heap_alloc(int size)
{
    CHECK(size <= (int)sizeof rooms[0]);
    CHECK(rooms_lent < ROOMS);
    if (rooms_lent >= no_room_from) {
        return NULL;
    }
    memset(&rooms[rooms_lent], 0x55, (size_t)size);
    return &rooms[rooms_lent++];
}

void heap_free(void *mem)
{
    CHECK(mem != NULL);
    freed++;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task->work, task == &children[0].task ? CHILD(0) : task->work);
    return editing;
}

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_PTR(task, &children[0].task);
    CHECK_FLOAT(range, 302500.0F);
    return leaving;
}

void njPrintC(Int loc, const char *s)
{
    (void)loc;
    CHECK(s != NULL);
    prints++;
}

int sound_play_for(int se, int id, int priority, int volume, int updates)
{
    (void)id;
    CHECK_INT(se, SE_RUBBLE_BLAST);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 0);
    CHECK_INT(updates, 30);
    noises++;
    return 0;
}

void dust_create(NJS_POINT3 *pos, const NJS_VECTOR *speed, Float scale)
{
    CHECK_FLOAT(scale, 6.0F);
    dust_at = *pos;
    dust_speed = *speed;
    dusts++;
}

Bool draw_in_view_any_step(Float x, Float y, Float z, Float radius)
{
    (void)x;
    (void)y;
    (void)z;
    CHECK_FLOAT(radius, 10.0F);
    return !hidden;
}

void draw_model(NJS_MODEL *model)
{
    pictured_model = model;
    pictured = placed(0.0F, 0.0F, 0.0F);
    pictured_side = placed(1.0F, 0.0F, 0.0F);
    pictured_up = placed(0.0F, 1.0F, 0.0F);
    pictures++;
}

/* the object with its runs and rows, and its blocks set up */
static void begin(Float runs, Float rows)
{
    children_begin();
    roll_all(0.5F);
    njInitMatrix(stack, 16, 0);
    rooms_lent = freed = prints = noises = dusts = orphans = pictures = 0;
    no_room_from = ROOMS;
    leaving = hidden = FALSE;
    frame_step = 0;
    frame_later_draws = 0;
    task_create(TASK_WORK, 3, BS(step));
    CHILD(0)->scl.x = runs;
    CHILD(0)->scl.y = rows;
    CHILD(0)->pos.x = 100.0F;
    STEP_CHILD(0);
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

static void land_on(int i)
{
    B(i)->collision->flags |= COLLISION_HIT;
}

/* one run of three rows, whose block has just begun to fall */
static void begin_fall(int i)
{
    begin(1.0F, 3.0F);
    land_on(i);
    run(1 + BLOCK_SHAKE_STEPS);
}

static void draw(int i)
{
    struct task *task = &children[BLOCK_CHILD(i)].task;

    task->draw(task);
}

/* ---- the build ----------------------------------------------------------- */

TEST(runs_stand_back_to_back)
{
    begin(2.9F, 3.0F);
    CHECK_INT(made, 1 + 2 + 24);
    CHECK_AT(CHILD(1)->pos, 100.0F, 0.0F, 0.0F);
    CHECK_AT(CHILD(2)->pos, 100.0F, 0.0F, -60.0F);
    CHECK_INT(children[2].task.parent == &children[0].task, 1);
    CHECK_AT(CHILD(3)->pos, 86.0F, -6.0F, 20.0F);
    CHECK_AT(CHILD(3 + 12 + 11)->pos, 115.0F, -6.0F, -79.0F);
    begin(1.0F, 4.0F); /* the pattern goes round */
    CHECK_INT(made, 1 + 1 + 16);
    CHECK_AT(B(12)->pos, 86.0F, -6.0F, -40.0F);
    CHECK_INT(SETUP(12, PIECE), 0);
    CHECK_INT(SETUP(11, PIECE), 11);
}

TEST(scales_are_held_between_1_and_50)
{
    begin(0.0F, -3.0F);
    CHECK_INT(made, 1 + 1 + 4);
    begin(99.0F, 1.0F);
    CHECK_INT(made, 1 + 50 + 200);
    begin(1.0F, 99.0F);
    CHECK_INT(made, 1 + 1 + 200);
    CHECK_INT(RUN(CHILD(RUN_TASK))->rows, 50);
}

TEST(blocks_are_thrown_out_and_off_the_ends)
{
    static const int across[4] = {-4, -2, 2, 4};
    static const int along[5][5] = {
        {0}, {3}, {3, -3}, {3, 0, -3}, {3, 0, 0, 3}};
    int rows, i;

    for (rows = 1; rows <= 4; rows++) {
        begin(1.0F, (Float)rows);
        for (i = 0; i < rows * 4; i++) {
            CHECK_INT(SETUP(i, THROW_X), across[i % 4]);
            CHECK_INT(SETUP(i, THROW_Z), along[rows][i / 4]);
        }
    }
}

/* ---- the fall ------------------------------------------------------------ */

TEST(a_block_landed_on_shakes_and_falls)
{
    begin(1.0F, 3.0F);
    run(5);
    CHECK_INT(B(3)->submode, BLOCK_WAIT);
    CHECK_INT(noises, 0);
    land_on(3);
    run(1);
    CHECK_INT(B(3)->submode, BLOCK_SHAKE);
    CHECK_INT(CHILD(RUN_TASK)->submode, 1);
    run(29);
    CHECK_INT(B(3)->submode, BLOCK_SHAKE);
    CHECK_INT(noises, 29);
    run(1);
    CHECK_INT(B(3)->submode, BLOCK_FALLING);
    CHECK_INT(TASK_TIMER(B(3)), 0);
    CHECK_AT(FALL(3)->speed, 4.0F * 0.85F * 0.24F, 0.0F, 3.0F * 0.85F * 0.24F);
    CHECK_NEAR(FALL(3)->spin.z, -4.0F * 768.0F * 0.85F, 0.5F);
    CHECK_NEAR(FALL(3)->spin.x, 3.0F * 768.0F * 0.85F, 0.5F);
    CHECK_INT(noises, 30);
}

TEST(a_throw_turns_with_its_block)
{
    begin(1.0F, 3.0F);
    B(7)->ang.y = 0x4000; /* thrown along x alone */
    land_on(7);
    run(31);
    CHECK_AT(FALL(7)->speed, 0.0F, 0.0F, -0.816F);
}

TEST(a_falling_block_gathers_speed)
{
    Float y = -8.0F, speed = 0.0F;
    int i;

    begin_fall(3);
    CHECK_FLOAT(B(3)->pos.y, -8.0F);
    for (i = 0; i < 20; i++) {
        run(1);
        y += speed;
        speed = (speed * 0.98F) - BLOCK_GRAVITY;
        CHECK_NEAR(B(3)->pos.y, y, 1e-3F);
    }
    CHECK_NEAR(FALL(3)->speed.x, 0.816F * KEPT_20, 1e-3F);
    CHECK_NEAR((Float)FALL(3)->ang_x, 1958.4F * (1.0F - KEPT_20) * 50.0F,
               21.0F);
}

TEST(neighbors_fall_after_it)
{
    static const int beside[12] = {0, 1, 0, 0, 1, 2, 1, 0, 0, 1, 0, 0};
    int i;

    begin_fall(5); /* the second row's second block */
    run(9);
    for (i = 0; i < 12; i++) {
        CHECK_INT(B(i)->submode, i == 5 ? BLOCK_FALLING : BLOCK_WAIT);
    }
    run(1);
    for (i = 0; i < 12; i++) {
        CHECK_INT(B(i)->submode, beside[i] ? BLOCK_FALLING : BLOCK_WAIT);
    }
    run(60);
    for (i = 0; i < 12; i++) {
        CHECK_INT(B(i)->submode, BLOCK_FALLING);
    }
}

TEST(a_block_is_gone_after_240_steps)
{
    begin_fall(3);
    run(240);
    CHECK_INT(B(3)->mode, BREAK_STEP_RUN);
    CHECK_INT(TASK_TIMER(B(3)), 240);
    run(1);
    CHECK_INT(B(3)->mode, BREAK_STEP_GONE);
    run(100);
    pictures = registered = 0;
    run(1);
    CHECK_INT(pictures, 0);
    CHECK_INT(registered, 0);
}

TEST(a_falling_block_raises_dust)
{
    begin_fall(3);
    run(3);
    CHECK_INT(dusts, 0);
    roll_all(0.11F);
    run(1);
    CHECK_INT(dusts, 0);
    roll_all(0.05F);
    run(1);
    CHECK_INT(dusts, 1);
    CHECK_AT(dust_at, B(3)->pos.x, B(3)->pos.y, B(3)->pos.z);
    CHECK_NEAR(dust_speed.x, FALL(3)->speed.x - (0.9F * 0.6F), 1e-3F);
    CHECK_NEAR(dust_speed.z, FALL(3)->speed.z - (0.9F * 0.6F), 1e-3F);
}

/* ---- the picture --------------------------------------------------------- */

TEST(a_block_wobbles_now_and_then)
{
    begin(1.0F, 1.0F);
    run(3);
    CHECK_INT(B(0)->tick, 0);
    roll_all(0.0F);
    run(1);
    CHECK_INT(B(0)->tick, 20);
    CHECK_INT(FALL(0)->amplitude_x, -5);
    roll_all(0.5F);
    run(2);
    CHECK_INT(FALL(0)->wobble_x, 4); /* the wave at -0.81 */
    draw(0);
    CHECK_AT(pictured, 86.4F, -6.0F, 20.4F);
    run(17);
    CHECK_INT(B(0)->tick, 1);
    run(1);
    CHECK_INT(FALL(0)->wobble_x, 0);
    CHECK_INT(FALL(0)->wobble_z, 0);
    run(5);
    CHECK_INT(B(0)->tick, 0);
}

TEST(the_run_quakes_once_landed_on)
{
    begin(1.0F, 1.0F);
    run(2);
    BLOCK(B(0))->quake = 0x4000;
    draw(0);
    CHECK_AT(pictured, 86.0F, -6.0F, 20.0F);
    land_on(3);
    run(1);
    BLOCK(B(0))->quake = 0x4000;
    draw(0);
    CHECK_AT(pictured, 86.0F, -5.5F, 20.0F);
    BLOCK(B(0))->quake = 0;
    run(1);
    CHECK_INT(BLOCK(B(0))->quake, 13600);
}

TEST(a_falling_block_tumbles)
{
    begin_fall(3);
    FALL(3)->ang_z = 0x4000;
    draw(3);
    CHECK_PTR(pictured_model, BS(pieces)[3].model);
    CHECK_AT(pictured_side, pictured.x, pictured.y + 1.0F, pictured.z);
    FALL(3)->ang_z = 0;
    FALL(3)->ang_x = 0x4000;
    draw(3);
    CHECK_AT(pictured_up, pictured.x, pictured.y, pictured.z + 1.0F);
    B(3)->submode = BLOCK_SHAKE; /* not before it falls */
    draw(3);
    CHECK_AT(pictured_up, pictured.x, pictured.y + 1.0F, pictured.z);
}

TEST(a_block_is_drawn_in_view_on_the_first_step)
{
    begin(1.0F, 1.0F);
    CHECK_INT(pictures, 0);
    run(1);
    CHECK_INT(pictures, 4);
    CHECK_INT(registered, 4);
    hidden = TRUE;
    run(1);
    CHECK_INT(pictures, 4);
    hidden = FALSE;
    frame_step = 1;
    run(1);
    CHECK_INT(pictures, 4);
    CHECK_INT(registered, 12);
    frame_later_draws = 1;
    run(1);
    CHECK_INT(pictures, 8);
}

/* ---- the rest ------------------------------------------------------------ */

TEST(the_editor_makes_the_runs_again)
{
    editing = TRUE;
    begin(2.0F, 3.0F);
    CHECK_INT(made, 3); /* and no blocks */
    CHECK_INT(prints, 0);
    CHILD(0)->scl.x = 3.0F;
    run(1);
    CHECK_INT(orphans, 2);
    CHECK_INT(made, 6);
    CHECK_INT(prints, 2);
}

TEST(it_gives_its_memory_back)
{
    int i;

    begin(1.0F, 2.0F);
    CHECK_INT(rooms_lent, 1 + 8);
    for (i = 0; i < 8; i++) {
        struct task *task = &children[BLOCK_CHILD(i)].task;

        task->destructor(task);
    }
    CHECK_INT(freed, 8);
    children[RUN_TASK].task.destructor(&children[RUN_TASK].task);
    CHECK_INT(freed, 9);
    CHECK_INT(orphans, 8);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(orphans, 9);
    leaving = TRUE;
    registered = 0;
    run(1);
    CHECK_INT(registered, 0);
}

TEST(a_block_without_memory_says_so)
{
    begin(1.0F, 1.0F);
    no_room_from = rooms_lent;
    B(0)->mode = BREAK_STEP_INIT;
    STEP_CHILD(BLOCK_CHILD(0));
    CHECK_INT(prints, 1);
    CHECK_INT(B(0)->mode, BREAK_STEP_RUN);
}
