/* modules/b_chaos7/death.c: the three effects as he dies */
#include "check.h"

#include <ninja.h>

void set_material(NJS_ARGB *mat);
#define njSetConstantMaterial set_material
#include "b_chaos7/death.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static NJS_MODEL models[3];
static NJS_MATERIAL materials[3];
static int draws, saves, fogs;
static Float alpha, frame_drawn;
static NJS_POINT3 at, side;
static NJS_ACTION *drawn;

void njFogDisable(void)
{
    fogs--;
}

void njFogEnable(void)
{
    fogs++;
}

void draw_control_save(void)
{
    saves++;
}

void draw_control_restore(void)
{
    saves--;
}

void draw_control_set(Uint32 control)
{
    CHECK_INT((int)control, (int)NJD_CONTROL_3D_CONSTANT_MATERIAL);
}

void set_material(NJS_ARGB *mat)
{
    CHECK_FLOAT(mat->r, 1.0F);
    CHECK_FLOAT(mat->g, 1.0F);
    CHECK_FLOAT(mat->b, 1.0F);
    alpha = mat->a;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    CHECK_INT(fogs, -1);
    CHECK_INT(saves, 1);
    drawn = action;
    frame_drawn = frame;
    at = placed(0.0F, 0.0F, 0.0F);
    side = placed(1.0F, 0.0F, 0.0F);
    draws++;
}

static void begin(void (*start)(struct task *task))
{
    int i;

    children_begin();
    njInitMatrix(stack, 16, 0);
    for (i = 0; i < 3; i++) {
        models[i].mats = &materials[i];
    }
    death_1_object.model = &models[0];
    death_2_object.model = &models[1];
    death_3_object.model = &models[2];
    draws = saves = fogs = 0;
    frame_step = 0;
    task_create(TASK_WORK, 1, start);
    CHILD(0)->pos.x = 1.0F;
    CHILD(0)->pos.y = 2.0F;
    CHILD(0)->pos.z = 3.0F;
    STEP_CHILD(0);
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

TEST(two_fade_in_and_hold_their_last_frame)
{
    static const struct {
        void (*start)(struct task *task);
        NJS_ACTION *action;
        Float fade;
        int first;
    } cases[] = {{chaos7_death_1_start, &death_1_action, 0.125F, 0},
                 {chaos7_death_2_start, &death_2_action, 0.25F, 8}};
    int i, n;

    for (i = 0; i < 2; i++) {
        begin(cases[i].start);
        CHECK_INT(draws, 0);
        for (n = 1; n <= 80; n++) {
            Float share = cases[i].fade * (Float)n;

            step(1);
            CHECK_PTR(drawn, cases[i].action);
            CHECK_FLOAT(alpha, share < 1.0F ? share : 1.0F);
            CHECK_NEAR(frame_drawn, n < 60 ? 31.0F / 60.0F * (Float)n : 31.0F,
                       1e-3F);
            CHECK_INT((int)materials[i].attr_texId,
                      cases[i].first + ((n / 2) % 8));
        }
        CHECK_AT(at, 1.0F, 2.0F, 3.0F);
        CHECK_AT(side, 2.0F, 2.0F, 3.0F);
        CHECK_INT(killed, 0);
        frame_step = 1;
        step(1);
        CHECK_INT(draws, 80);
    }
}

TEST(the_third_plays_twice_turning)
{
    int count;

    begin(chaos7_death_3_start);
    step(1);
    CHECK_PTR(drawn, &death_3_action);
    CHECK_FLOAT(alpha, 0.0F);
    CHECK_NEAR(frame_drawn, 31.0F / 120.0F, 1e-4F);
    step(15);
    CHECK_NEAR(alpha, 15.0F * 31.0F / 120.0F / 8.0F, 1e-3F);
    CHECK_INT(CHILD(0)->ang.y, 16 * 0x100);
    step(34);
    CHECK_FLOAT(alpha, 1.0F);
    CHECK_INT((int)materials[2].attr_texId, 16 + ((50 / 2) % 8));
    step(50);
    CHECK_NEAR(alpha, (31.0F - (99.0F * 31.0F / 120.0F)) / 11.0F, 1e-3F);
    step(14);
    CHECK_INT(CHILD(0)->ang.y, 114 * 0x100);
    CHILD(0)->ang.y = 0x4000 - 0x100;
    step(1);
    CHECK_AT(side, 1.0F, 2.0F, 2.0F);
    for (count = 115; killed == 0; count++) {
        CHECK(count < 300);
        step(1);
    }
    CHECK_NEAR((Float)count, 240.0F, 2.0F);
    CHECK_INT(draws, count - 1);
    begin(chaos7_death_3_start);
    frame_step = 1;
    step(5);
    CHECK_INT(draws, 0);
}
