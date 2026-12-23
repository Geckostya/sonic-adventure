/* modules/b_chaos2/trail.c: the shrinking sprites a thrown drop leaves */
#include "check.h"

#include <ninja.h>

void set_material(NJS_ARGB *mat);
#define njSetConstantMaterial set_material
#include "b_chaos2/trail.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static NJS_ARGB color;
static NJS_POINT3 at;
static int destroyed, draws, saved;
static Float size;

void set_material(NJS_ARGB *mat)
{
    color = *mat;
}

void draw_control_save(void)
{
    saved++;
}

void draw_control_restore(void)
{
    saved--;
}

void task_destroy(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    destroyed++;
}

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    CHECK_PTR(sp, &trail_sprite);
    CHECK_INT(n, 0);
    CHECK_INT((int)attr, NJD_SPRITE_ALPHA | NJD_SPRITE_SCALE);
    CHECK_FLOAT(sp->sx, sp->sy);
    CHECK_INT(saved, 1);
    size = sp->sx;
    at = placed(0.0F, 0.0F, 0.0F);
    draws++;
}

TEST(it_shrinks_away_in_fifteen_steps)
{
    int i;

    children_begin();
    njInitMatrix(stack, 16, 0);
    task_create(TASK_WORK, 1, chaos2_trail_step);
    CHILD(0)->pos.x = 10.0F;
    CHILD(0)->pos.y = 20.0F;
    for (i = 1; i < 15; i++) {
        STEP_CHILD(0);
        CHECK_INT(draws, i);
        CHECK_NEAR(size, 1.0F - ((Float)i / 15.0F), 1e-5F);
        CHECK_NEAR(color.r, size - 1.0F, 1e-5F);
        CHECK_FLOAT(color.a, 1.0F);
        CHECK_AT(at, 10.0F, 20.0F, 0.0F);
        CHECK_INT(saved, 0);
    }
    CHECK_INT(destroyed, 0);
    STEP_CHILD(0);
    if (destroyed == 0) { /* the sum may round to just over 0 */
        CHECK_NEAR(size, 0.0F, 1e-5F);
        STEP_CHILD(0);
    }
    CHECK_INT(destroyed, 1);
}
