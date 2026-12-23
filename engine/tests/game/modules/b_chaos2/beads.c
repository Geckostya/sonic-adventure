/* modules/b_chaos2/beads.c: the beads that rise inside the ball */
#include "check.h"

#include <ninja.h>
#include <stdlib.h>

#include "b_chaos2/beads.c"

#define CHILD_HEAP_ALLOC
#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define BEAD(i) ((struct bead *)children[i].task.extra)

static NJS_MATRIX stack[16];
static struct task_work eye, body;
static struct task parent;
static int destroyed, draws;
static NJS_POINT3 at, ahead;
static Float width, height;

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *owner)
{
    CHECK_PTR(owner, &parent);
    return task_create(flags, 1, step);
}

void task_destroy(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    destroyed++;
}

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    CHECK_PTR(sp, &ribbon_sprite);
    CHECK_INT(n, 0);
    CHECK_INT((int)attr,
              NJD_SPRITE_ALPHA | NJD_SPRITE_SCALE | NJD_SPRITE_COLOR);
    width = sp->sx;
    height = sp->sy;
    at = placed(0.0F, 0.0F, 0.0F);
    ahead = placed(0.0F, 0.0F, 1.0F);
    draws++;
}

static void begin(void)
{
    children_begin();
    roll_all(0.5F);
    njInitMatrix(stack, 16, 0);
    memset(&eye, 0, sizeof eye);
    memset(&body, 0, sizeof body);
    camera_work = &eye;
    boss_work = &body;
    body.pos.x = 100.0F;
    body.pos.y = 50.0F;
    destroyed = draws = 0;
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

TEST(half_to_all_of_the_count_start)
{
    static const struct {
        Float share;
        int count, beads;
    } cases[] = {{0.0F, 8, 4}, {0.5F, 8, 6},   {0.999F, 8, 8},
                 {0.0F, 1, 0}, {0.999F, 1, 1}, {0.5F, 0, 0}};
    int i;

    for (i = 0; i < 6; i++) {
        begin();
        rolls[0] = cases[i].share;
        chaos2_beads_create(&parent, cases[i].count, 2.0F);
        CHECK_INT(made, cases[i].beads);
        if (made > 0) {
            CHECK_FLOAT(BEAD(made - 1)->scale, 2.5F);
        }
    }
    begin();
    no_tasks = TRUE;
    chaos2_beads_create(&parent, 8, 2.0F);
    CHECK_INT(made, 0);
    CHECK_INT(records, 0);
}

TEST(a_bead_starts_on_the_balls_lower_half)
{
    static const struct {
        Float across, along, x, y, z;
    } cases[] = {{0.5F, 0.5F, 0.0F, 0.0F, 0.0F},
                 {0.0F, 0.5F, 13.7137F, 5.6006F, 0.0F},
                 {0.5F, 0.75F, 0.0F, 1.2394F, -6.8568F},
                 {0.0F, 0.0F, 13.7137F, 16.8208F, 13.7137F}};
    int i;

    for (i = 0; i < 4; i++) {
        begin();
        rolls[0] = 0.999F;
        chaos2_beads_create(&parent, 1, 1.0F);
        roll_all(0.5F);
        rolls[0] = cases[i].across;
        rolls[1] = cases[i].along;
        step(1);
        CHECK_AT(CHILD(0)->pos, cases[i].x, cases[i].y + 0.55F, cases[i].z);
        CHECK_FLOAT(BEAD(0)->speed, 0.55F);
        CHECK_NEAR(BEAD(0)->top, ((19.590952F - cases[i].y) * 1.4F) - 11.0F,
                   2e-2F);
        CHECK_FLOAT(BEAD(0)->radius, 1.5F);
        CHECK_INT(BEAD(0)->spin, 1092); /* six degrees */
        CHECK_INT(BEAD(0)->ang, 1092);
    }
}

TEST(it_circles_as_it_rises_facing_the_camera)
{
    begin();
    rolls[0] = 0.999F;
    chaos2_beads_create(&parent, 1, 2.0F);
    step(1);
    BEAD(0)->alpha = 0.5F;
    BEAD(0)->ang = 0;
    CHILD(0)->pos.y = 7.0F;
    children[0].task.draw(&children[0].task);
    CHECK_AT(at, 101.5F, 57.0F, 0.0F);
    CHECK_AT(ahead, 101.5F, 57.0F, 1.0F);
    CHECK_NEAR(width, 1.25F, 1e-4F);
    CHECK_NEAR(height, 1.25F * 1.3F, 1e-4F);
    BEAD(0)->ang = 0x4000;
    eye.ang.y = 0x4000;
    children[0].task.draw(&children[0].task);
    CHECK_AT(at, 100.0F, 57.0F, 1.5F);
    CHECK_AT(ahead, 101.0F, 57.0F, 1.5F);
    CHECK_NEAR(width, 1.25F * 1.3F, 1e-4F);
    CHECK_NEAR(height, 1.25F, 1e-4F);
    eye.ang.y = 0;
    eye.ang.x = 0x4000;
    children[0].task.draw(&children[0].task);
    CHECK_AT(ahead, 100.0F, 56.0F, 1.5F);
}

TEST(it_fades_in_and_out)
{
    int count = 0;

    begin();
    rolls[0] = 0.999F;
    chaos2_beads_create(&parent, 1, 1.0F);
    step(1);
    CHECK_NEAR(BEAD(0)->alpha, 0.05F, 1e-5F);
    step(9);
    CHECK_NEAR(BEAD(0)->alpha, 0.5F, 1e-5F);
    step(12);
    CHECK_INT(CHILD(0)->mode, BEAD_RISE);
    CHECK_NEAR(BEAD(0)->alpha, 1.0F, 0.051F);
    /* it starts to fade out over its top, at 16.427 */
    step(8);
    CHECK_INT(CHILD(0)->mode, BEAD_RISE);
    CHECK_NEAR(CHILD(0)->pos.y, 16.5F, 1e-3F);
    step(1);
    CHECK_INT(CHILD(0)->mode, BEAD_FADE_OUT);
    while (destroyed == 0) {
        step(1);
        CHECK(++count < 24);
    }
    CHECK(count >= 20);
    CHECK_INT(draws, 30 + count);
}
