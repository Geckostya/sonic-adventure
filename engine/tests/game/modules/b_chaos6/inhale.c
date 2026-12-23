/* modules/b_chaos6/inhale.c: the cones at his mouth as he breathes in */
#include "check.h"

#include <ninja.h>

#include "b_chaos6/inhale.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static struct task_work body;
static struct chaos chaos;
static Float alpha;
static NJS_POINT3 at[2], tip;
static int draws, saves;

void draw_control_save(void)
{
    saves++;
}

void draw_control_restore(void)
{
    saves--;
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    CHECK_FLOAT(r + g + b, 0.0F);
    alpha = a;
}

void draw_tree(NJS_OBJECT *object)
{
    int inner = draws & 1;

    CHECK_PTR(object,
              inner ? &chaos6_inhale_inner_object : &chaos6_inhale_object);
    CHECK_INT(saves, 1);
    at[inner] = placed(0.0F, 0.0F, 0.0F);
    tip = placed(1.0F, 0.0F, 0.0F);
    draws++;
}

static void begin(void)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&body, 0, sizeof body);
    memset(&chaos, 0, sizeof chaos);
    body.ang.y = 0x4000;
    boss_work = &body;
    chaos_record = &chaos;
    chaos.motion.current = BODY_INHALING;
    boss_points[0].pos.x = 10.0F;
    boss_points[0].pos.y = 20.0F;
    boss_points[0].pos.z = 30.0F;
    draws = saves = 0;
    task_create(TASK_WORK, 1, chaos6_inhale_step);
}

TEST(it_fades_in_holds_while_he_inhales_and_fades_out)
{
    int count;

    begin();
    STEP_CHILD(0);
    CHECK_NEAR(alpha, 0.025F, 1e-5F);
    for (count = 1; CHILD(0)->mode == INHALE_IN; count++) {
        STEP_CHILD(0);
    }
    CHECK_NEAR((Float)count, 30.0F, 1.0F);
    CHECK_FLOAT(alpha, 0.75F);
    for (count = 0; count < 50; count++) {
        STEP_CHILD(0);
    }
    CHECK_INT(CHILD(0)->mode, INHALE_HOLD);
    CHECK_FLOAT(alpha, 0.75F);
    chaos.motion.current = BODY_INHALING + 1;
    STEP_CHILD(0);
    CHECK_FLOAT(alpha, 0.75F);
    STEP_CHILD(0);
    CHECK_NEAR(alpha, 0.725F, 1e-5F);
    for (count = 1; killed == 0; count++) {
        STEP_CHILD(0);
    }
    CHECK_NEAR((Float)count, 30.0F, 1.0F);
    CHECK_INT(saves, 0);
}

TEST(the_cones_stand_at_his_mouth)
{
    begin();
    STEP_CHILD(0);
    CHECK_INT(draws, 2);
    CHECK_AT(at[0], 10.0F, 11.698F, 29.274F);
    CHECK_AT(at[1], 10.0F, -4.905F, 27.821F);
    CHECK_AT(tip, 11.667F, -4.905F, 27.821F);
    body.ang.y = 0;
    boss_points[0].pos.x = 0.0F;
    children[0].task.draw(&children[0].task);
    CHECK_AT(at[0], -0.726F, 11.698F, 30.0F);
}

TEST(each_cone_scrolls_from_its_first_uvs)
{
    int i;

    begin();
    for (i = 0; i < INHALE_UVS; i++) {
        chaos6_inhale_uvs[i].tex.v = (Sint16)i;
        chaos6_inhale_inner_uvs[i].tex.v = (Sint16)(1000 + i);
    }
    chaos6_inhale_reset();
    STEP_CHILD(0);
    CHECK_INT(chaos6_inhale_uvs[63].tex.v, 63);
    CHECK_INT(chaos6_inhale_inner_uvs[63].tex.v, 1063);
    STEP_CHILD(0);
    STEP_CHILD(0);
    CHECK_INT(chaos6_inhale_uvs[63].tex.v, 113);
    CHECK_INT(chaos6_inhale_uvs[0].tex.v, 50);
    CHECK_INT(chaos6_inhale_inner_uvs[63].tex.v, 1093);
    chaos6_inhale_reset(); /* the scrolled ones aren't kept */
    begin();
    STEP_CHILD(0);
    CHECK_INT(chaos6_inhale_uvs[63].tex.v, 63);
}
