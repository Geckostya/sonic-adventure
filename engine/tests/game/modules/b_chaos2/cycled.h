/* the effects whose texture cycles while a motion plays, and which darken
 * away over its last three tenths. a test defines before this:
 * STEP, MATERIALS, FIRST, the frames FRAMES played in STEPS steps, and LEAD,
 * the steps before the first that advances. it takes the game's file with
 * njSetConstantMaterial defined as set_material, and calls cycled_drawn from
 * its fake of what draws the model */
#ifndef TESTS_GAME_B_CHAOS2_CYCLED_H
#define TESTS_GAME_B_CHAOS2_CYCLED_H

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static NJS_ARGB color;
static int destroyed, draws, saves, restores;
static struct {
    Float frame, red, green, blue;
    int texture;
    NJS_POINT3 at, corner;
} drawn;

void set_material(NJS_ARGB *mat)
{
    color = *mat;
}

void draw_control_save(void)
{
    saves++;
}

void draw_control_restore(void)
{
    restores++;
}

void task_destroy(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    destroyed++;
}

static void cycled_drawn(Float frame)
{
    CHECK_FLOAT(color.a, 1.0F);
    CHECK_INT(saves, restores + 1);
    drawn.frame = frame;
    drawn.red = color.r;
    drawn.green = color.g;
    drawn.blue = color.b;
    drawn.texture = (int)MATERIALS[0].attr_texId;
    drawn.at = placed(0.0F, 0.0F, 0.0F);
    drawn.corner = placed(1.0F, 1.0F, 1.0F);
    draws++;
}

static void begin(void)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    destroyed = draws = saves = restores = 0;
    task_create(TASK_WORK, 1, STEP);
    CHILD(0)->pos.x = 10.0F;
    CHILD(0)->pos.y = 20.0F;
    CHILD(0)->pos.z = 30.0F;
}

TEST(it_plays_and_darkens_once)
{
    Float frame, dark;
    int i;

    begin();
    for (i = 1 - LEAD; i < STEPS; i++) {
        STEP_CHILD(0);
        CHECK_INT(destroyed, 0);
        CHECK_INT(draws, i + LEAD);
        frame = (Float)i * FRAMES / (Float)STEPS;
        CHECK_NEAR(drawn.frame, frame, 1e-3F);
        CHECK_INT(drawn.texture, FIRST + (i / 2 % 8));
        dark = (frame / FRAMES) - 0.7F;
        dark = dark > 0.0F ? -dark / 0.3F : 0.0F;
        CHECK_NEAR(drawn.red, dark, 1e-3F);
        CHECK_FLOAT(drawn.green, drawn.red);
        CHECK_FLOAT(drawn.blue, drawn.red);
        /* what draws next draws bright, but for the ripple's color */
#ifndef KEEPS_COLOR
        CHECK_FLOAT(color.r, 0.0F);
        CHECK_FLOAT(color.g, 0.0F);
        CHECK_FLOAT(color.b, 0.0F);
#endif
        CHECK_INT(saves, restores);
    }
    /* the frame's sum may round to just under its end */
    STEP_CHILD(0);
    if (destroyed == 0) {
        STEP_CHILD(0);
    }
    CHECK_INT(destroyed, 1);
    CHECK(draws <= STEPS + LEAD);
    CHECK_AT(placed(0.0F, 0.0F, 0.0F), 0.0F, 0.0F, 0.0F);
}

#endif
