/* modules/b_e101_r/e101_r.c: the stage's task, which waits and starts the
 * fight, and the sky's, which draws the sky and the sea */
#include "check.h"

#include <ninja.h>

void draw_backdrop(NJS_OBJECT *object);
#define njSimpleDrawObject draw_backdrop
#include "b_e101_r/e101_r.c"

#define CHILD_FLAGS TASK_WORK
#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static struct task_work eye;
static NJS_MODEL sea_model;
static NJS_MATERIAL sea_paint;
static char order[64];
static Bool control;
static int skies, seas, fogs, released, loaded;
static NJS_POINT3 sky_at, sky_x, sea_at, sea_x;
static Float far_clip, sky_far;

/* ---- the fakes ---------------------------------------------------------- */

Bool event_in_control(void)
{
    return control;
}

void e101_r_load(void)
{
    strcat(order, "load ");
}

void e101_mk2_create(void)
{
    strcat(order, "boss ");
}

void stream_reset(void)
{
    strcat(order, "reset ");
}

void stream_request_music(int music)
{
    CHECK_INT(music, MUSIC_BOSSE101);
    strcat(order, "music ");
}

void e101_r_release(void)
{
    strcat(order, "release ");
}

void texture_load_pvm(char *name, NJS_TEXLIST *list)
{
    CHECK_STR(name, "E101R_BG");
    CHECK_PTR(list, &e101_r_bg_texlist);
    loaded++;
}

void njClipZ(Float n, Float f)
{
    CHECK_FLOAT(n, -3.0F);
    far_clip = f;
}

void njFogDisable(void)
{
    fogs--;
}

void njFogEnable(void)
{
    fogs++;
}

void draw_backdrop(NJS_OBJECT *object)
{
    CHECK_INT(fogs, -1);
    sky_far = far_clip;
    if (object == &e101_r_sky_object) {
        sky_at = placed(0.0F, 0.0F, 0.0F);
        sky_x = placed(1.0F, 1.0F, 1.0F);
        skies++;
    } else {
        CHECK_PTR(object, &e101_r_sea_object);
        CHECK(skies > seas); /* the sea draws after the sky */
        sea_at = placed(0.0F, 0.0F, 0.0F);
        sea_x = placed(1.0F, 1.0F, 1.0F);
        seas++;
    }
}

static void begin(void (*step)(struct task *task))
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&eye, 0, sizeof eye);
    camera_work = &eye;
    eye.pos.x = 10.0F;
    eye.pos.y = 20.0F;
    eye.pos.z = 30.0F;
    sea_model.mats = &sea_paint;
    e101_r_sea_object.model = &sea_model;
    frame_step = 0;
    order[0] = 0;
    control = FALSE;
    skies = seas = fogs = released = loaded = 0;
    task_create(TASK_WORK, 1, step);
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* ---- the stage ---------------------------------------------------------- */

TEST(the_fight_starts_after_two_steps_and_the_event)
{
    begin(e101_r_step);
    step(2);
    CHECK_PTR(children[0].task.step, e101_r_run);
    CHECK_INT(CHILD(0)->mode, E101_R_INIT);
    control = TRUE;
    step(5);
    CHECK_INT(CHILD(0)->mode, E101_R_WAIT_EVENT);
    control = FALSE;
    step(1);
    CHECK_STR(order, "");
    step(5);
    CHECK_STR(order, "load boss reset music ");
    CHECK_INT(CHILD(0)->mode, E101_R_FIGHT);
    children[0].task.destructor(&children[0].task);
    CHECK_STR(order, "load boss reset music release ");
}

/* ---- the sky ------------------------------------------------------------ */

TEST(the_sky_and_the_sea_follow_the_camera)
{
    begin(e101_r_sky_step);
    step(3);
    CHECK_INT(loaded, 1);
    CHECK_INT(skies, 3);
    CHECK_INT(seas, 3);
    CHECK_INT(fogs, 0);
    CHECK_FLOAT(sky_far, -10000.0F);
    CHECK_FLOAT(far_clip, -3000.0F);
    CHECK_AT(sky_at, 10.0F, 0.0F, 30.0F); /* but not up */
    CHECK_AT(sky_x, 11.0F, 1.0F, 31.0F);
    CHECK_AT(sea_at, 10.0F, 0.0F, 30.0F);
    CHECK_AT(sea_x, 12.0F, 1.0F, 32.0F);
    CHECK_AT(placed(0.0F, 0.0F, 0.0F), 0.0F, 0.0F, 0.0F);
    children[0].task.draw(&children[0].task);
    CHECK_INT(seas, 4);
}

TEST(the_sea_turns_through_ten_textures)
{
    int i;

    begin(e101_r_sky_step);
    for (i = 1; i <= 45; i++) {
        step(1);
        CHECK_INT((int)sea_paint.attr_texId, (i % 20) / 2);
    }
    frame_step = 1; /* it turns on where nothing draws */
    skies = seas = 0;
    step(1);
    CHECK_INT((int)sea_paint.attr_texId, 3);
    CHECK_INT(skies, 0);
    CHECK_INT(seas, 0);
}

TEST(a_stopped_sky_only_draws)
{
    begin(e101_r_sky_step);
    step(3);
    CHILD(0)->mode = SKY_STOP;
    step(5);
    CHECK_INT(CHILD(0)->timer, 3);
    CHECK_INT(skies, 8);
    CHECK_INT(loaded, 1);
}
