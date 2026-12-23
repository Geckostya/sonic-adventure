/* modules/b_chaos7/building.c: the buildings, which blow apart as Chaos's
 * ball of light hurts them, and their pieces */
#include "check.h"

#include "src/smoke/wide.h"

#include "b_chaos7/building.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static NJS_OBJECT ground, own;
static NJS_MODEL model;
static struct collision_work touch;
static Bool leaves, editing, near;
static Float reach;
static int draws, labels, adds, removes, frees, gone, stepped, dropped, blasts;
static struct task_spec *pieces;
static NJS_OBJECT *drawn;
static NJS_POINT3 at, side, blast;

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

NJS_OBJECT *world_object_alloc(void)
{
    return &ground;
}

void world_add(Sint32 flags, struct task *task, NJS_OBJECT *object)
{
    CHECK_INT((int)flags, WORLD_LARGE);
    CHECK_PTR(task, &children[0].task);
    CHECK_PTR(object, &ground);
    adds++;
}

void world_remove(struct task *task, NJS_OBJECT *object)
{
    CHECK_PTR(task, &children[0].task);
    CHECK_PTR(object, WORLD_MODEL(CHILD(0))->world);
    removes++;
}

void world_object_free(NJS_OBJECT *object)
{
    CHECK_PTR(object, WORLD_MODEL(CHILD(0))->world);
    frees++;
}

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    CHECK_PTR(pos, &CHILD(0)->pos);
    reach = radius;
    return near;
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
    CHECK_FLOAT(scale, 2.0F);
    blast.x = x;
    blast.y = y;
    blast.z = z;
    blasts++;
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
    leaves = editing = near = FALSE;
    edit_mode = 0;
    draws = labels = adds = removes = frees = gone = 0;
    stepped = dropped = blasts = 0;
    pieces = NULL;
    task_create(TASK_WORK, 1, step);
    CHILD(0)->pos.x = 100.0F;
    CHILD(0)->pos.y = 20.0F;
    CHILD(0)->pos.z = 300.0F;
    CHILD(0)->ang.y = 0x4000;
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

TEST(each_building_has_its_model_shape_and_pieces)
{
    static const struct {
        void (*step)(struct task *task);
        NJS_OBJECT *object, *first, *last;
        Float radius, half_height;
    } cases[] = {{chaos7_gray_building_step, &gray_building_object,
                  &gray_building_piece_0_object, &gray_building_piece_6_object,
                  300.0F, 70.65F},
                 {chaos7_brown_building_step, &brown_building_object,
                  &brown_building_piece_0_object,
                  &brown_building_piece_6_object, 455.0F, 102.0F},
                 {chaos7_red_building_step, &red_building_object,
                  &red_building_piece_0_object, &red_building_piece_6_object,
                  470.0F, 140.2F}};
    int i;

    for (i = 0; i < 3; i++) {
        begin(cases[i].step);
        cases[i].object->model = &model;
        cases[i].object->evalflags = 0xff;
        step(1);
        CHECK_INT(adds, 1);
        CHECK_FLOAT(children[0].collision.radius, cases[i].radius);
        CHECK_FLOAT(children[0].shapes[0].center.y, cases[i].half_height);
        CHECK_PTR(ground.model, &model);
        CHECK_FLOAT(ground.pos[0], 100.0F);
        CHECK_FLOAT(ground.pos[1], 20.0F);
        CHECK_FLOAT(ground.pos[2], 300.0F);
        CHECK_INT((int)ground.ang[1], 0x4000);
        CHECK_INT((int)ground.evalflags,
                  0xff & ~(int)(NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_ANG));
        step(1);
        CHECK_PTR(drawn, cases[i].object);
        CHECK_AT(at, 100.0F, 20.0F, 300.0F);
        CHECK_AT(side, 100.0F, 20.0F, 299.0F);
        CHECK_FLOAT(reach, cases[i].radius);
        strike(COLLISION_ITEM);
        step(1);
        CHECK(pieces != NULL);
        CHECK((void *)(size_t)pieces[0].var == (void *)cases[i].first);
        CHECK((void *)(size_t)pieces[6].var == (void *)cases[i].last);
        CHECK(pieces[7].step == NULL);
    }
}

TEST(only_an_item_breaks_it)
{
    begin(chaos7_gray_building_step);
    near = TRUE;
    step(2);
    CHECK((CHILD(0)->flags & WORLD_TESTED) != 0);
    strike(COLLISION_PLAYER);
    step(3);
    CHECK_INT(CHILD(0)->mode, BUILDING_STANDING);
    CHECK_INT(registered, 4);
    CHILD(0)->flags &= ~COLLISION_DAMAGED;
    touch.kind = COLLISION_ITEM;
    step(1);
    CHECK_INT(CHILD(0)->mode, BUILDING_STANDING);
    near = FALSE;
    step(1);
    CHECK((CHILD(0)->flags & WORLD_TESTED) == 0);
}

TEST(a_broken_one_goes_with_its_pieces)
{
    begin(chaos7_red_building_step);
    near = TRUE;
    step(1);
    strike(COLLISION_ITEM);
    step(2);
    CHECK((CHILD(0)->flags & WORLD_TESTED) == 0);
    CHECK_INT(draws, 1);
    step(180);
    CHECK_INT(stepped, 181);
    CHECK_INT(gone, 0);
    CHECK_INT(removes, 0);
    step(1);
    CHECK_INT(gone, 1);
    CHECK_INT(removes, 1);
    CHECK_INT(frees, 1);
    CHECK_INT(dropped, 1);
}

TEST(leaving_takes_it_out_of_the_world)
{
    begin(chaos7_gray_building_step);
    step(1);
    leaves = TRUE;
    step(1);
    CHECK_INT(draws, 0);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(removes, 1);
    CHECK_INT(frees, 1);
    CHECK_INT(dropped, 1);
    CHECK_INT(killed, 1);
    begin(chaos7_gray_building_step);
    building_destroy(&children[0].task);
    CHECK_INT(removes, 0);
    CHECK_INT(killed, 1);
}

TEST(the_editor_shows_it)
{
    begin(chaos7_brown_building_step);
    edit_mode = 1;
    step(1);
    CHECK_PTR(drawn, &brown_building_object);
    CHECK_INT(labels, 0);
    editing = TRUE;
    step(1);
    CHECK_INT(labels, 6);
    CHECK_INT(adds, 0);
}

static void begin_piece(void)
{
    begin(building_piece_step);
    WORLD_MODEL(CHILD(0))->world = &own;
}

TEST(a_piece_starts_round_the_building_and_blows)
{
    begin_piece();
    rolls[1] = 0.5F;
    rolls[2] = 0.0F;
    step(1);
    CHECK_AT(CHILD(0)->pos, 175.0F, 0.0F, 150.0F);
    CHECK_AT(CHILD(0)->scl, 0.25F, 1.15F, 0.25F);
    CHECK_INT(blasts, 0);
    CHECK_INT(draws, 0);
    CHILD(0)->ang.y = 0;
    step(1);
    CHECK_AT(blast, 175.0F, 0.0F, 150.0F);
    CHECK_AT(CHILD(0)->pos, 175.25F, 1.15F, 150.25F);
    CHECK_PTR(drawn, &own);
    step(9);
    CHECK_INT(blasts, 1);
    CHECK_AT(CHILD(0)->pos, 177.5F, (10.0F * 1.15F) - (45.0F * 0.05F), 152.5F);
    CHECK_INT(CHILD(0)->ang.x, 10 * 0x10);
    CHECK_INT(CHILD(0)->ang.y, 10 * 0x10);
}

/* a known bug: it reads its own kind, not its building's, and nothing sets
 * it, so each building's pieces spread as the gray one's */
TEST(a_piece_spreads_by_a_kind_of_its_own)
{
    begin_piece();
    CHILD(0)->tick = KIND_RED;
    step(1);
    CHECK_NEAR(CHILD(0)->pos.x, 100.0F + (470.0F * 0.25F), 0.02F);
}

TEST(a_piece_raises_one_column_in_the_sea)
{
    int count = 0;

    begin_piece();
    step(1);
    while (CHILD(0)->mode != PIECE_SPLASHED) {
        step(1);
        CHECK(++count < 300);
    }
    CHECK_INT(made, 2);
    CHECK(children[1].task.step == chaos7_column_step);
    CHECK_FLOAT(CHILD(1)->pos.y, 0.0F);
    CHECK_FLOAT(CHILD(1)->scl.x, 3.0F);
    CHECK_NEAR(CHILD(1)->pos.x, CHILD(0)->pos.x - 0.25F, 1e-3F);
    CHECK(CHILD(0)->pos.y < 0.0F);
    step(50);
    CHECK_INT(made, 2);
    CHECK_INT(draws, count + 50);
    CHILD(0)->mode = PIECE_IDLE;
    step(1);
    CHECK_INT(draws, count + 50);
    begin_piece();
    step(2);
    no_tasks = TRUE;
    CHILD(0)->pos.y = -1.0F;
    step(1);
    CHECK_INT(CHILD(0)->mode, PIECE_SPLASHED);
    leaves = TRUE;
    step(1);
    CHECK_INT(draws, 2);
}
