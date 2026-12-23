/* modules/stg09/gold.c: the heap of gold that rises with the rings
 * deposited, and the wall before it */
#include "check.h"

#include "stg09/gold.c"

#include "src/object/objects.h"

static int statue = -1, copies, scrolls;
static Float tested;
static NJS_OBJECT copy;

int casino_rings_deposited;

Bool placement_try_leave_by(struct task *task, Float range)
{
    return leaves;
}

static Bool far;

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    CHECK_FLOAT(radius, 600.0F);
    return !far;
}

void casino_world_add(struct task *task, NJS_OBJECT *object, Float radius,
                      Sint32 flags)
{
    copies++;
    ((struct gold_heap_vars *)&task->work->vars)->object = &copy;
}

void casino_world_remove(struct task *task)
{
    copies--;
}

void casino_world_test_near(struct task *task, Float radius)
{
    tested = radius;
    copy.pos[1] = task->work->pos.y;
}

void uv_scroll_save(struct uv_scroll *rows, int count)
{
    scrolls++;
}

void uv_scroll_release(struct uv_scroll *rows, int count)
{
    scrolls--;
}

void sonic_statue_set_level(int level)
{
    statue = level;
}

static void begin(void)
{
    world_begin();
    gold_heap_step(SELF);
}

static void step(int deposited)
{
    casino_rings_deposited = deposited;
    SELF->step(SELF);
}

TEST(it_rises_with_the_rings_to_four_hundred)
{
    begin();
    step(0);
    CHECK_FLOAT(VARS(WORK)->height, -92.0F);
    CHECK_FLOAT(copy.pos[1], 20.0F - 92.0F);
    CHECK_FLOAT(tested, 592.0F);
    CHECK_FLOAT(WORK->collision->shapes[0].center.y, -92.0F - 8.0F + 49.0F);
    step(100);
    CHECK_NEAR(VARS(WORK)->height, -69.0F, 1e-4F);
    CHECK_NEAR(copy.pos[1], 20.0F - 69.0F, 1e-4F);
    step(400);
    CHECK_NEAR(VARS(WORK)->height, 0.0F, 1e-6F);
    step(5000);
    CHECK_NEAR(VARS(WORK)->height, 0.0F, 1e-6F);
}

TEST(for_knuckles_it_is_always_full)
{
    begin();
    character = CHARACTER_KNUCKLES;
    step(0);
    CHECK_FLOAT(VARS(WORK)->height, 0.0F);
}

TEST(the_statue_rises_by_levels)
{
    static const int levels[][2] = {{0, 0},    {199, 0},  {200, 1},  {999, 1},
                                    {1000, 2}, {2499, 2}, {2500, 3}, {4999, 3},
                                    {5000, 4}, {99999, 4}};
    int i;

    begin();
    for (i = 0; i < 10; i++) {
        step(levels[i][0]);
        CHECK_INT(statue, levels[i][1]);
    }
}

TEST(rings_count_while_a_heap_stands)
{
    struct task *second;

    casino_rings_deposited = 50;
    CHECK_INT(gold_heap_get_rings(), 0);
    CHECK_INT(gold_heap_set_rings(3), FALSE);
    begin();
    CHECK_INT(gold_heap_get_rings(), 50);
    CHECK_INT(gold_heap_set_rings(70), TRUE);
    CHECK_INT(casino_rings_deposited, 70);
    second = task_create(TASK_WORK, 0, gold_heap_step);
    gold_heap_step(second);
    second->destructor(second);
    CHECK_INT(gold_heap_get_rings(), 70);
    SELF->destructor(SELF);
    CHECK_INT(gold_heap_get_rings(), 0);
    CHECK_INT(copies, 0);
    CHECK_INT(scrolls, 0);
}

TEST(far_off_nothing_moves)
{
    begin();
    far = TRUE;
    step(200);
    CHECK_INT(statue, -1);
    CHECK_INT(registers, 0);
    CHECK_INT(draws, 0);
}

TEST(it_draws_where_it_stands)
{
    begin();
    step(200);
    SELF->draw(SELF);
    CHECK_PTR(drawn[draws - 1].what, &gold_heap_object);
    CHECK_VEC(drawn[draws - 1].at, 10.0F, 20.0F - 46.0F, 30.0F, 1e-4F);
    CHECK_POPPED();
}

TEST(the_wall_stands_until_the_heap_is_full)
{
    struct task *wall;

    begin();
    wall = task_create(TASK_WORK, 0, gold_wall_step);
    place(&wall->work->scl, 5.0F, 6.0F, 7.0F);
    casino_rings_deposited = 399;
    gold_wall_step(wall);
    CHECK_FLOAT(wall->work->collision->shapes->radius, 15.0F);
    CHECK_FLOAT(wall->work->collision->shapes->size_y, 16.0F);
    CHECK_FLOAT(wall->work->collision->shapes->size_z, 17.0F);
    CHECK_INT(registers, 0);
    gold_wall_step(wall);
    CHECK_INT(registers, 1);
    casino_rings_deposited = 400;
    gold_wall_step(wall);
    CHECK_INT(registers, 1);
    /* with no heap it stands whatever was deposited */
    SELF->destructor(SELF);
    gold_wall_step(wall);
    CHECK_INT(registers, 2);
}

TEST(an_edited_wall_takes_its_new_size)
{
    world_begin();
    gold_wall_step(SELF);
    editing = TRUE;
    WORK->scl.x = 20.0F;
    gold_wall_step(SELF);
    CHECK_POPPED();
    editing = FALSE;
    gold_wall_step(SELF);
    gold_wall_step(SELF);
    CHECK_FLOAT(WORK->collision->shapes->radius, 30.0F);
}
