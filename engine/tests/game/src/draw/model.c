/* src/draw/model.c: the port's layer for the model draws */
#include <stdio.h>
#include <string.h>

#include "check.h"

/* the host's header, ahead of the Dreamcast's, which draws inline */
#include "../../../../sa1/live.h"

#ifndef SA_DC_ENGINE
#define SA_DC_ENGINE ((sa_engine *)0)
#endif

#include "draw/model.c"

#include "fakes/xmtrx.h"

static char calls[256];
static NJS_MODEL model;
static NJS_OBJECT object;
static NJS_ACTION action;
static Float given_aspect;
static size_t given_scratch;

#define CALL(...)                                                              \
    snprintf(calls + strlen(calls), sizeof calls - strlen(calls), __VA_ARGS__)

#define CHECK_CALLS(expected)                                                  \
    do {                                                                       \
        CHECK_STR(calls, expected);                                            \
        calls[0] = 0;                                                          \
    } while (0)

void present_untimed(int begin)
{
    CALL("untimed %d;", begin);
}

Int present_record(enum present_kind kind, const void *what, Int count, Int a,
                   Float pri, Uint32 attr)
{
    CHECK_INT(kind, PRESENT_MODEL);
    CHECK_PTR(what, &model);
    CHECK_INT(count, 0);
    CHECK_INT(a, 0);
    CHECK_FLOAT(pri, 0.0F);
    CHECK_INT(attr, 0);
    CALL("record;");
    return 0;
}

sa_result sa_present_live(sa_engine *engine, const sa_draw_live *draw)
{
    CHECK_PTR(draw->geometry, &model);
    CHECK_INT(draw->format, SA_SA1_BASIC);
    CHECK_INT(draw->instance, 0);
    CALL("draw %d;", (int)((const struct sa1_live_state *)draw->state)->how);
    return SA_OK;
}

void sa1_live_screen(Float aspect_x, void *scratch)
{
    given_aspect = aspect_x;
    given_scratch = (size_t)scratch;
}

void sa1_live_run(void)
{
    CALL("run;");
}

void sa1_live_forms(Bool on)
{
    CALL("forms %d;", on);
}

void sa1_live_forget(void)
{
    CALL("forget;");
}

void njGetkmPointer(void)
{
    CALL("open;");
}

void njSetkmPointer(void)
{
    CALL("close;");
}

void njDrawObject(NJS_OBJECT *obj)
{
    CHECK_PTR(obj, &object);
    CALL("ninja object;");
}

void njAction(NJS_ACTION *act, Float frame)
{
    CHECK_PTR(act, &action);
    CALL("ninja action %g;", frame);
}

void draw_tree(NJS_OBJECT *obj)
{
    CHECK_PTR(obj, &object);
    CALL("tree;");
}

void draw_action(NJS_ACTION *act, Float frame)
{
    CHECK_PTR(act, &action);
    CALL("action %g;", frame);
}

TEST(a_model_draws_and_is_kept)
{
    draw_model(&model);
    CHECK_CALLS("untimed 1;record;draw 1;untimed 0;");
    draw_model_nested(&model);
    CHECK_CALLS("untimed 1;record;draw 0;untimed 0;");
    draw_model_unculled(&model);
    CHECK_CALLS("draw 2;");
}

TEST(a_skip_draws_nothing)
{
    event_skipping = TRUE;
    draw_model(&model);
    draw_model_nested(&model);
    draw_model_unculled(&model);
    CHECK_CALLS("");
}

TEST(later_steps_draw_only_a_later_picture)
{
    frame_step = 1;
    draw_model(&model);
    draw_model_nested(&model);
    CHECK_CALLS("");
    draw_model_unculled(&model);
    CHECK_CALLS("draw 2;");
    frame_later_draws = TRUE;
    draw_model(&model);
    CHECK_CALLS("untimed 1;record;draw 1;untimed 0;");
    frame_step = 2;
    draw_model(&model);
    CHECK_CALLS("");
}

TEST(a_land_run_opens_and_closes_ninjas_context)
{
    draw_models_begin();
    CHECK_CALLS("run;open;");
    _nj_parameterkm_.TSPPARAMBUFFER = 0;
    draw_models_end();
    CHECK_CALLS("close;");
    CHECK_INT(_nj_parameterkm_.TSPPARAMBUFFER, MODULATE_ALPHA);
    draw_bake_forget();
    CHECK_CALLS("forget;");
    draw_take_point_lights();
    CHECK_CALLS("");
}

TEST(the_scratch_lies_past_the_palettes_sets)
{
    Uint32 at;

    for (at = 0x0c100000; at < 0x0c104000; at += 0x7e0) {
        _nj_vertex_buf_ = (NJS_VERTEX_BUF *)(size_t)at;
        port_draw_aspect = 1.5F;
        draw_model_init();
        CHECK_FLOAT(given_aspect, 1.5F);
        CHECK_INT(given_scratch % OC_LINE, 0);
        CHECK(given_scratch >= at + OC_LINE);
        CHECK(given_scratch <= at + OC_SIZE);
        CHECK(given_scratch % OC_SIZE > OC_SIZE / 2);
        CHECK_PTR(sa1_live_palette, draw_colors.words);
    }
}

/* the window is 640 by 480, and a point 100 ahead shows 5 to a unit */
static void window(void)
{
    static NJS_MATRIX stack[4];

    njInitMatrix(stack, 4, 0);
    _nj_screen_.dist = 500.0F;
    _nj_screen_.cx = 320.0F;
    _nj_screen_.cy = 240.0F;
    _nj_near_clip_ = 1.0F;
    _nj_far_clip_ = 3000.0F;
    _nj_2d_clip_[0].x = _nj_2d_clip_[0].y = 0.0F;
    _nj_2d_clip_[1].x = 640.0F;
    _nj_2d_clip_[1].y = 480.0F;
    _nj_scr_aspect_y_ = 1.0F;
    port_view_aspect = 1.0F;
}

TEST(a_sphere_is_in_view_by_its_depth)
{
    window();
    CHECK(draw_in_view(0.0F, 0.0F, -8.9F, 10.0F));
    CHECK(!draw_in_view(0.0F, 0.0F, -9.0F, 10.0F));
    CHECK(draw_in_view(0.0F, 0.0F, 3010.0F, 10.0F));
    CHECK(!draw_in_view(0.0F, 0.0F, 3010.5F, 10.0F));
}

TEST(a_sphere_is_in_view_by_its_sides)
{
    window();
    CHECK(draw_in_view(-73.9F, 0.0F, 90.0F, 10.0F));
    CHECK(!draw_in_view(-74.1F, 0.0F, 90.0F, 10.0F));
    CHECK(draw_in_view(73.9F, 0.0F, 90.0F, 10.0F));
    CHECK(!draw_in_view(74.1F, 0.0F, 90.0F, 10.0F));
    port_view_aspect = 0.5F;
    CHECK(draw_in_view(137.9F, 0.0F, 90.0F, 10.0F));
    CHECK(!draw_in_view(138.1F, 0.0F, 90.0F, 10.0F));
}

/* @bug: the top is scaled by the screen's middle, not its distance, and the
 * bottom is held to the right edge */
TEST(a_spheres_top_and_bottom_are_tested_wide)
{
    window();
    CHECK(draw_in_view(0.0F, -84.9F, 90.0F, 10.0F));
    CHECK(!draw_in_view(0.0F, -85.1F, 90.0F, 10.0F));
    CHECK(draw_in_view(0.0F, 89.9F, 90.0F, 10.0F));
    CHECK(!draw_in_view(0.0F, 90.1F, 90.0F, 10.0F));
    _nj_scr_aspect_y_ = 2.0F;
    CHECK(draw_in_view(0.0F, -47.4F, 90.0F, 10.0F));
    CHECK(!draw_in_view(0.0F, -47.6F, 90.0F, 10.0F));
}

/* a sphere that ends on the window's edge: out at the left and the top, in at
 * the right and the bottom */
TEST(a_sphere_at_the_windows_very_edge)
{
    window();
    _nj_screen_.dist = 640.0F;
    CHECK(!draw_in_view(-42.0F, 0.0F, 54.0F, 10.0F));
    CHECK(draw_in_view(42.0F, 0.0F, 54.0F, 10.0F));
    CHECK(!draw_in_view(0.0F, -58.0F, 54.0F, 10.0F));
    CHECK(draw_in_view(0.0F, 50.0F, 54.0F, 10.0F));
}

TEST(a_sphere_is_measured_from_the_matrix_on_the_first_step)
{
    window();
    njTranslate(NULL, 0.0F, 0.0F, 90.0F);
    CHECK(draw_in_view(73.9F, 0.0F, 0.0F, 10.0F));
    CHECK(!draw_in_view(74.1F, 0.0F, 0.0F, 10.0F));
    frame_step = 1;
    CHECK(!draw_in_view(0.0F, 0.0F, 0.0F, 10.0F));
    CHECK(draw_in_view_any_step(0.0F, 0.0F, 0.0F, 10.0F));
}

static void check_light(Float x, Float y, Float z)
{
    CHECK_FLOAT(sa1_live_light.x, x);
    CHECK_FLOAT(sa1_live_light.y, y);
    CHECK_FLOAT(sa1_live_light.z, z);
}

TEST(a_light_divides_from_the_one_given)
{
    draw_set_light(1.0F, 2.0F, 4.0F);
    check_light(1.0F, 2.0F, 4.0F);
    draw_divide_light(2.0F);
    check_light(0.5F, 1.0F, 2.0F);
    draw_divide_light(4.0F);
    check_light(0.25F, 0.5F, 1.0F);
    draw_reset_light();
    check_light(1.0F, 2.0F, 4.0F);
}

TEST(shading_is_got_and_put_whole)
{
    struct draw_shading shading;

    draw_set_light(1.0F, 2.0F, 4.0F);
    draw_divide_light(2.0F);
    draw_set_palette(3);
    CHECK_PTR(sa1_live_palette, draw_palettes[3]);
    draw_get_shading(&shading);
    draw_set_light(9.0F, 9.0F, 9.0F);
    draw_set_palette(0);
    CHECK_PTR(sa1_live_palette, draw_colors.words);
    draw_put_shading(&shading);
    check_light(0.5F, 1.0F, 2.0F);
    CHECK_PTR(sa1_live_palette, draw_palettes[3]);
    draw_reset_light();
    check_light(1.0F, 2.0F, 4.0F);
}

static void draw_both(void)
{
    draw_tree_like_ninja(&object);
    draw_action_like_ninja(&action, 2.5F);
}

TEST(ninjas_forms_need_every_flag_and_no_clip)
{
    static const char ninja[] = "ninja object;ninja action 2.5;";

    _nj_control_3d_flag_ = NINJA_FORMS_CONTROL;
    _nj_constant_attr_or_ = UNLIT_TRANSLUCENT;
    draw_both();
    CHECK_CALLS("forms 1;tree;forms 0;forms 1;action 2.5;forms 0;");
    _nj_control_3d_flag_ |= NJD_CONTROL_3D_MODEL_CLIP;
    draw_both();
    CHECK_CALLS(ninja);
    _nj_control_3d_flag_ = NJD_CONTROL_3D_CONSTANT_ATTR;
    draw_both();
    CHECK_CALLS(ninja);
    _nj_control_3d_flag_ = NINJA_FORMS_CONTROL;
    _nj_constant_attr_or_ = NJD_FLAG_USE_ALPHA;
    draw_both();
    CHECK_CALLS(ninja);
}
