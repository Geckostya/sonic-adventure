/* modules/b_chaos7/breakable.c: the cars and walls, and their pieces */
#include "check.h"

#include "src/smoke/wide.h"

#include "b_chaos7/breakable.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static struct collision_work touch;
static Bool leaves, editing;
static int draws, labels, gone, stepped, dropped, blasts, scattered, splashes;
static struct task_spec *pieces;
static NJS_OBJECT *drawn;
static NJS_POINT3 at, side;

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_PTR(task, &children[0].task);
    CHECK_FLOAT(range, 4010.0F * 4010.0F);
    return leaves;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    return editing;
}

void placement_kill(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    gone++;
}

void njPrintC(Int loc, const char *s)
{
    (void)loc;
    CHECK_INT(s[0], '>');
    labels++;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

struct task *task_create_children(struct task_spec *spec, struct task *parent)
{
    CHECK_PTR(parent, &children[0].task);
    pieces = spec;
    return NULL;
}

void task_step_children(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    stepped++;
}

void task_destroy_children(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    dropped++;
}

void explosion_create_at(Float x, Float y, Float z, Float scale)
{
    CHECK_FLOAT(x, 100.0F);
    CHECK_FLOAT(y, 20.0F);
    CHECK_FLOAT(z, 300.0F);
    CHECK_FLOAT(scale, 2.0F);
    blasts++;
}

void ring_scatter(Float x, Float y, Float z, int count)
{
    CHECK_FLOAT(x, 100.0F);
    CHECK_FLOAT(y, 20.0F);
    CHECK_FLOAT(z, 300.0F);
    CHECK_INT(count, 1);
    scattered++;
}

void splash_create(NJS_POINT3 *pos, NJS_VECTOR *speed, Float scale)
{
    CHECK_PTR(pos, &CHILD(0)->pos);
    CHECK_FLOAT(speed->x, 0.0F);
    CHECK_FLOAT(speed->y, 1.0F);
    CHECK_FLOAT(speed->z, 0.0F);
    CHECK_FLOAT(scale, 1.0F);
    splashes++;
}

void draw_tree(NJS_OBJECT *object)
{
    drawn = object;
    at = placed(0.0F, 0.0F, 0.0F);
    side = placed(1.0F, 0.0F, 0.0F);
    draws++;
}

static void begin(void (*step)(struct task *task))
{
    children_begin();
    roll_all(0.75F);
    njInitMatrix(stack, 16, 0);
    memset(&touch, 0, sizeof touch);
    leaves = editing = FALSE;
    edit_mode = 0;
    draws = labels = gone = stepped = dropped = 0;
    blasts = scattered = splashes = 0;
    pieces = NULL;
    task_create(TASK_WORK, 1, step);
    CHILD(0)->pos.x = 100.0F;
    CHILD(0)->pos.y = 20.0F;
    CHILD(0)->pos.z = 300.0F;
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

static void strike(Uint8 kind)
{
    touch.kind = kind;
    children[0].collision.hit = &touch;
    CHILD(0)->flags |= COLLISION_DAMAGED;
}

TEST(each_kind_has_its_model_shape_and_pieces)
{
    static const struct {
        void (*step)(struct task *task);
        NJS_OBJECT *object, *first, *last;
        Float radius, width;
        int hurtable;
    } cases[] = {
        {chaos7_red_car_step, &red_car_object, &red_car_piece_0_object,
         &red_car_piece_5_object, 27.48F, 13.51F, 1},
        {chaos7_yellow_car_step, &yellow_car_object, &yellow_car_piece_0_object,
         &yellow_car_piece_5_object, 27.48F, 13.51F, 1},
        {chaos7_blue_car_step, &blue_car_object, &blue_car_piece_0_object,
         &blue_car_piece_5_object, 27.48F, 13.51F, 1},
        {chaos7_wall_a_step, &wall_a_object, &wall_a_piece_0_object,
         &wall_a_piece_5_object, 38.01F, 37.88F, 1},
        {chaos7_wall_b_step, &wall_b_object, &wall_b_piece_0_object,
         &wall_b_piece_5_object, 16.99F, 16.38F, 1},
        {chaos7_wall_c_step, &wall_c_object, NULL, NULL, 11.36F, 11.26F, 0}};
    int i;

    for (i = 0; i < 6; i++) {
        begin(cases[i].step);
        step(2);
        CHECK_PTR(drawn, cases[i].object);
        CHECK_INT(draws, 1);
        CHECK_INT(registered, 1);
        CHECK_FLOAT(children[0].collision.radius, cases[i].radius);
        CHECK_FLOAT(children[0].shapes[0].radius, cases[i].width);
        CHECK_INT((children[0].shapes[0].flags & SHAPE_HURTABLE) != 0,
                  cases[i].hurtable);
        strike(COLLISION_ITEM);
        step(1);
        CHECK_INT(blasts, 1);
        CHECK_INT(scattered, 0);
        if (cases[i].first == NULL) {
            CHECK_PTR(pieces, NULL);
        } else {
            CHECK((void *)(size_t)pieces[0].var == (void *)cases[i].first);
            CHECK((void *)(size_t)pieces[5].var == (void *)cases[i].last);
            CHECK(pieces[6].step == NULL);
        }
    }
}

TEST(a_player_gets_a_ring_as_he_breaks_it)
{
    begin(chaos7_red_car_step);
    step(1);
    strike(COLLISION_PLAYER);
    step(1);
    CHECK_INT(scattered, 1);
    CHECK_INT(CHILD(0)->mode, BREAKABLE_BROKEN);
    step(181);
    CHECK_INT(gone, 0);
    CHECK_INT(blasts, 1);
    CHECK_INT(draws, 1);
    step(1);
    CHECK_INT(gone, 1);
    CHECK_INT(stepped, 182);
    CHECK_INT(dropped, 1);
}

TEST(it_turns_about_z_and_y)
{
    begin(chaos7_blue_car_step);
    CHILD(0)->ang.y = 0x4000;
    step(2);
    CHECK_AT(at, 100.0F, 20.0F, 300.0F);
    CHECK_AT(side, 100.0F, 20.0F, 299.0F);
    CHILD(0)->ang.y = 0;
    CHILD(0)->ang.z = 0x4000;
    CHILD(0)->ang.x = 0x4000; /* this one doesn't count */
    step(1);
    CHECK_AT(side, 100.0F, 21.0F, 300.0F);
}

TEST(it_leaves_and_the_editor_shows_it)
{
    begin(chaos7_wall_c_step);
    edit_mode = 1;
    step(1);
    CHECK_PTR(drawn, &wall_c_object);
    CHECK_INT(labels, 0);
    editing = TRUE;
    step(1);
    CHECK_INT(labels, 6);
    leaves = TRUE;
    step(1);
    CHECK_INT(draws, 2);
    leaves = FALSE;
    edit_mode = 0;
    step(1);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(dropped, 1);
    CHECK_INT(killed, 1);
}

static void begin_piece(void)
{
    begin(breakable_piece_step);
    MODEL(CHILD(0))->object = &wall_a_piece_2_object;
}

TEST(a_piece_flies_falls_and_spins)
{
    begin_piece();
    rolls[1] = 0.5F;
    rolls[2] = 0.0F;
    step(1);
    CHECK_AT(CHILD(0)->scl, 0.25F, 0.9F, -0.5F);
    CHECK_AT(CHILD(0)->pos, 100.0F, 20.0F, 300.0F);
    CHECK_INT(draws, 0);
    step(10);
    CHECK_AT(CHILD(0)->pos, 102.5F, 20.0F + 9.0F - (45.0F * 0.05F), 295.0F);
    CHECK_INT(CHILD(0)->ang.x, 10 * 0x100);
    CHECK_INT(CHILD(0)->ang.y, 10 * 0x100);
    CHECK_PTR(drawn, &wall_a_piece_2_object);
    CHECK_INT(draws, 10);
}

TEST(a_piece_splashes_once)
{
    int count = 0;

    begin_piece();
    step(1);
    while (CHILD(0)->mode != PIECE_SPLASHED) {
        step(1);
        CHECK(++count < 300);
    }
    CHECK_INT(splashes, 1);
    CHECK_INT(made, 2);
    CHECK(children[1].task.step == chaos7_column_step);
    CHECK_FLOAT(CHILD(1)->pos.y, 0.0F);
    CHECK_FLOAT(CHILD(1)->scl.x, 1.0F);
    CHECK_NEAR(CHILD(1)->pos.z, CHILD(0)->pos.z - 0.25F, 1e-3F);
    step(20);
    CHECK_INT(splashes, 1);
    CHECK_INT(made, 2);
    CHECK_INT(draws, count + 20);
    begin_piece();
    no_tasks = TRUE;
    step(1);
    CHILD(0)->pos.y = -0.1F;
    step(1);
    CHECK_INT(splashes, 1);
    leaves = TRUE;
    step(1);
    CHECK_INT(draws, 1);
}
