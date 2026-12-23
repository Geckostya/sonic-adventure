/* src/chaos/emeralds.c: the emeralds that circle a Chaos and fly home */
#include "check.h"

#include "chaos/emeralds.c"

#include "fakes/xmtrx.h"

static struct task tasks[4];
static struct task_work works[4], boss;
static struct emerald records[4];
static struct chaos_form form;
static NJS_POINT3 home;
static int made, destroys, kills, draws, drawn_frame;
static Float drawn_scale;
static struct task *destroyed;
static Bool full;
static NJS_MATRIX stack[8];
static NJS_POINT3 drawn_at;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    struct task *task = &tasks[made];

    CHECK_INT(flags, TASK_WORK | TASK_MOTION);
    CHECK_INT(level, 2);
    if (full) {
        return NULL;
    }
    memset(task, 0, sizeof *task);
    memset(&works[made], 0, sizeof works[made]);
    task->work = &works[made++];
    task->step = step;
    return task;
}

void *heap_alloc(int size)
{
    CHECK_INT(size, sizeof(struct emerald));
    memset(&records[made - 1], 0xff, sizeof records[0]);
    return &records[made - 1];
}

void task_destroy(struct task *task)
{
    destroys++;
    destroyed = task;
}

void task_kill(struct task *task)
{
    kills++;
}

void njDrawSprite3D(NJS_SPRITE *sprite, Int n, Uint32 attr)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};

    CHECK_PTR(sprite, &chaos_emerald_sprite);
    CHECK_INT(attr, NJD_SPRITE_ALPHA | NJD_SPRITE_SCALE);
    CHECK_FLOAT(sprite->sx, sprite->sy);
    drawn_scale = sprite->sx;
    drawn_frame = n;
    njCalcPoint(NULL, &zero, &drawn_at);
    draws++;
}

static void check_point(const NJS_POINT3 *point, Float x, Float y, Float z)
{
    CHECK_NEAR(point->x, x, 0.01F);
    CHECK_NEAR(point->y, y, 0.01F);
    CHECK_NEAR(point->z, z, 0.01F);
}

static struct task *setup(void)
{
    memset(&boss, 0, sizeof boss);
    boss_work = &boss;
    boss.pos.x = 100.0F;
    boss.pos.y = 5.0F;
    boss.pos.z = 200.0F;
    home.x = 100.0F;
    home.y = 15.0F;
    home.z = 230.0F;
    chaos_params = &form;
    form.orbit_radius = 32.5F;
    form.orbit_height = 20.0F;
    made = destroys = kills = draws = frame_step = 0;
    full = FALSE;
    njInitMatrix(stack, 8, 0);
    chaos_emerald_clear();
    return chaos_emerald_create(&home, 2);
}

/* the steps an emerald grows for. the console's compiler rounds 1 / 15
 * down, so there it takes 16, as the shrink does here too */
#define GROW_STEPS 15

static void steps(struct task *task, int count)
{
    while (count-- > 0) {
        task->step(task);
    }
}

TEST(an_emerald_grows_at_home)
{
    struct task *task = setup();
    struct emerald *emerald = task->extra;
    int i;

    check_point(&works[0].pos, 100.0F, 15.0F, 230.0F);
    CHECK_INT(VARS(&works[0])->sprite[0], 6);
    CHECK_PTR(chaos_emerald_slots[2], task);
    VARS(&works[0])->tick = 9;
    VARS(&works[0])->glint = 9;
    steps(task, 1);
    CHECK_INT(works[0].mode, EMERALD_GROW);
    CHECK_INT(VARS(&works[0])->tick, 0);
    CHECK_INT(VARS(&works[0])->glint, 0);
    CHECK_NEAR((Float)emerald->ang, 16384.0F, 1.0F);
    CHECK_FLOAT(emerald->radius, 30.0F);
    CHECK_FLOAT(emerald->height, 35.0F);
    CHECK_FLOAT(emerald->bob, 2.0F);
    CHECK_INT(emerald->bob_ang, 0);
    CHECK_NEAR(VARS(&works[0])->scale, 1.0F / 15.0F, 0.001F);
    CHECK_INT(draws, 1);
    CHECK_NEAR(drawn_scale, 1.0F / 15.0F, 0.001F);
    CHECK_PTR(task->draw, chaos_emerald_draw);
    for (i = 2; works[0].mode == EMERALD_GROW; i++) {
        check_point(&works[0].pos, 100.0F, 15.0F, 230.0F);
        steps(task, 1);
        CHECK(i < 20);
    }
    CHECK_INT(i, GROW_STEPS + 1);
}

/* it flies 0.9 a step toward its place on a circle that widens by 1 a
 * step, and turns a degree a step */
TEST(an_emerald_circles)
{
    struct task *task = setup();
    struct emerald *emerald = task->extra;
    NJS_POINT3 last, to, way;
    int i;

    steps(task, GROW_STEPS);
    CHECK_INT(works[0].mode, EMERALD_CIRCLE);
    for (i = 1; i <= 80; i++) {
        Angle ang = 0x4000 + (i * 182);
        Float radius = i <= 3 ? 29.0F + (Float)i : 32.5F;

        last = works[0].pos;
        to.x = 100.0F + (njCos(ang) * radius);
        to.y = 35.0F + (2.0F * njSin((i - 1) * 0xc00));
        to.z = 200.0F + (njSin(ang) * radius);
        steps(task, 1);
        CHECK_NEAR((Float)emerald->ang, (Float)ang, 1.0F);
        CHECK_INT(emerald->bob_ang, i * 0xc00);
        way = to;
        njSubVector(&way, &last);
        if (njScalor(&way) <= 0.9F) {
            check_point(&works[0].pos, to.x, to.y, to.z);
        } else {
            Float share = 0.9F / njScalor(&way);

            check_point(&works[0].pos, last.x + (way.x * share),
                        last.y + (way.y * share), last.z + (way.z * share));
        }
        CHECK_INT(drawn_frame, 6 + ((i / 3) % 3));
        check_point(&drawn_at, works[0].pos.x, works[0].pos.y, works[0].pos.z);
    }
    CHECK_FLOAT(emerald->radius, 32.5F);
}

TEST(an_emerald_goes_home_and_ends)
{
    struct task *task = setup();
    int i;

    steps(task, GROW_STEPS);
    works[0].pos.x = 100.0F + 1.81F + 0.9F;
    chaos_emerald_return_all();
    CHECK_INT(works[0].mode, EMERALD_RETURN);
    steps(task, 1);
    CHECK_INT(works[0].mode, EMERALD_RETURN);
    check_point(&works[0].pos, 101.81F, 15.0F, 230.0F);
    steps(task, 1);
    CHECK_INT(works[0].mode, EMERALD_RETURN);
    steps(task, 1);
    CHECK_INT(works[0].mode, EMERALD_SHRINK);
    check_point(&works[0].pos, 100.01F, 15.0F, 230.0F);
    chaos_emerald_return_all(); /* not one that shrinks */
    CHECK_INT(works[0].mode, EMERALD_SHRINK);
    CHECK_PTR(chaos_emerald_slots[2], task);
    draws = 0;
    for (i = 1; kills == 0; i++) {
        steps(task, 1);
        CHECK(i < 20);
    }
    CHECK_INT(i, 17);
    CHECK_INT(draws, 15);
    CHECK_PTR(chaos_emerald_slots[2], NULL);
    CHECK(VARS(&works[0])->scale <= 0.0F);
}

TEST(an_emerald_at_the_very_edges)
{
    struct task *task = setup();

    steps(task, GROW_STEPS);
    home.x = home.y = home.z = 0.0F;
    works[0].pos = home;
    works[0].pos.x = 2.0F * EMERALD_SPEED;
    works[0].mode = EMERALD_RETURN;
    CHECK_FLOAT(njDistanceP2P(&home, &works[0].pos), 2.0F * EMERALD_SPEED);
    steps(task, 1);
    CHECK_INT(works[0].mode, EMERALD_RETURN);
    works[0].mode = EMERALD_SHRINK;
    VARS(&works[0])->scale = 1.0F / SCALE_PARTS;
    steps(task, 1);
    CHECK_FLOAT(VARS(&works[0])->scale, 0.0F);
    CHECK_INT(kills, 1);
}

TEST(the_first_slot)
{
    struct task *task;

    setup();
    task = chaos_emerald_create(&home, 0);
    CHECK_PTR(chaos_emerald_slots[0], task);
    chaos_emerald_return_all();
    CHECK_INT(works[1].mode, EMERALD_RETURN);
    chaos_emerald_clear();
    CHECK_PTR(chaos_emerald_slots[0], NULL);
}

TEST(an_emerald_draws_on_the_first_step)
{
    struct task *task = setup();

    VARS(&works[0])->scale = 0.75F;
    VARS(&works[0])->glint = 1;
    frame_step = 1;
    chaos_emerald_draw(task);
    CHECK_INT(draws, 0);
    frame_step = 0;
    chaos_emerald_draw(task);
    CHECK_INT(draws, 1);
    CHECK_INT(drawn_frame, 7);
    CHECK_FLOAT(drawn_scale, 0.75F);
    CHECK_FLOAT(chaos_emerald_color.a, 0.5F);
    check_point(&drawn_at, 100.0F, 15.0F, 230.0F);
    CHECK_INT(_stack_size_, 1);
}

TEST(a_slot_holds_one)
{
    struct task *first = setup();
    struct task *next;

    next = chaos_emerald_create(&home, 2);
    CHECK_INT(destroys, 1);
    CHECK_PTR(destroyed, first);
    CHECK_PTR(chaos_emerald_slots[2], next);
    chaos_emerald_create(&home, 6);
    CHECK_INT(destroys, 1);
    CHECK_INT(VARS(&works[2])->sprite[0], 18);
    full = TRUE;
    CHECK_PTR(chaos_emerald_create(&home, 0), NULL);
    CHECK_PTR(chaos_emerald_slots[0], NULL);
    chaos_emerald_return_all();
    CHECK_INT(works[1].mode, EMERALD_RETURN);
    CHECK_INT(works[2].mode, EMERALD_RETURN);
#ifdef SA_US
    next->work = NULL;
    chaos_emerald_return_all();
#endif
    chaos_emerald_clear();
    works[2].mode = 0;
    chaos_emerald_return_all();
    CHECK_INT(works[2].mode, 0);
}
