/* modules/b_e101_r/glow.c: the glow's fades, its textures and its draw */
#include "check.h"

#include <ninja.h>
#include <string.h>

#include "b_e101_r/glow.c"

#include "system/frame.h"
#include "system/port.h"

static _Alignas(16) Uint8 models[0xa19c + sizeof(NJS_OBJECT)];
static NJS_MODEL glow_model;
static NJS_MATERIAL paint;
static int draws, untimed;
static Float alpha;

void present_untimed(int begin)
{
    untimed += begin ? 1 : -1;
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    CHECK_FLOAT(r + g + b, 3.0F);
    alpha = a;
}

void njDrawObject(NJS_OBJECT *object)
{
    CHECK_PTR(object, models + 0xa19c);
    CHECK_INT(untimed, 1);
    draws++;
}

static void begin(void)
{
    NJS_OBJECT object;

    memset(&object, 0, sizeof object);
    glow_model.mats = &paint;
    object.model = &glow_model;
    memcpy(models + 0xa19c, &object, sizeof object);
    e101_r_models = models;
    e101_mk2_glow_init();
    frame_step = frame_later_draws = 0;
    draws = untimed = 0;
}

static void step(int count)
{
    while (count-- > 0) {
        e101_mk2_glow_step();
    }
}

TEST(it_fades_in_slower_than_out)
{
    begin();
    step(5);
    CHECK_FLOAT(glow_fade, 0.0F);
    e101_mk2_glow_show(TRUE);
    step(25);
    CHECK_NEAR(glow_fade, 0.5F, 1e-4F);
    step(26);
    CHECK_FLOAT(glow_fade, 1.0F);
    step(5);
    CHECK_FLOAT(glow_fade, 1.0F);
    e101_mk2_glow_show(FALSE);
    step(10);
    CHECK_NEAR(glow_fade, 0.5F, 1e-4F);
    step(11);
    CHECK_FLOAT(glow_fade, 0.0F);
}

TEST(it_turns_through_eight_textures)
{
    int i;

    begin();
    for (i = 1; i <= 40; i++) {
        step(1);
        CHECK_INT((int)paint.attr_texId, 9 + ((i / 2) % 8));
    }
}

TEST(it_draws_while_any_is_left)
{
    static const struct {
        int step, later, draws;
    } cases[] = {{0, 0, 1}, {1, 0, 0}, {1, 1, 1}, {2, 1, 0}};
    int i;

    begin();
    e101_mk2_glow_draw();
    CHECK_INT(draws, 0);
    e101_mk2_glow_show(TRUE);
    step(10);
    for (i = 0; i < 4; i++) {
        draws = 0;
        frame_step = cases[i].step;
        frame_later_draws = cases[i].later;
        e101_mk2_glow_draw();
        CHECK_INT(draws, cases[i].draws);
        CHECK_INT(untimed, 0);
    }
    CHECK_NEAR(alpha, 0.1F, 1e-5F);
    frame_step = 0;
    draws = 0;
    e101_mk2_glow_clear();
    e101_mk2_glow_draw();
    CHECK_INT(draws, 0);
}
