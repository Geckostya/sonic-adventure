/* src/draw/model.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "draw/model.c"

#include "src/smoke/smoke.h"

TEST(draw_model_init_runs)
{
    smoke_boot();
    draw_model_init();
    smoke_frames(60);
}

TEST(draw_model_runs)
{
    smoke_boot();
    draw_model((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(draw_model_nested_runs)
{
    smoke_boot();
    draw_model_nested((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(draw_model_unculled_runs)
{
    smoke_boot();
    draw_model_unculled((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(draw_models_begin_runs)
{
    smoke_boot();
    draw_models_begin();
    smoke_frames(60);
}

TEST(draw_models_end_runs)
{
    smoke_boot();
    draw_models_end();
    smoke_frames(60);
}

TEST(draw_bake_forget_runs)
{
    smoke_boot();
    draw_bake_forget();
    smoke_frames(60);
}

TEST(draw_in_view_any_step_runs)
{
    smoke_boot();
    draw_in_view_any_step(1.0F, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(draw_in_view_runs)
{
    smoke_boot();
    draw_in_view(1.0F, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(draw_set_light_runs)
{
    smoke_boot();
    draw_set_light(1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(draw_divide_light_runs)
{
    smoke_boot();
    draw_divide_light(1.0F);
    smoke_frames(60);
}

TEST(draw_reset_light_runs)
{
    smoke_boot();
    draw_reset_light();
    smoke_frames(60);
}

TEST(draw_set_palette_runs)
{
    smoke_boot();
    draw_set_palette(0);
    smoke_frames(60);
}

TEST(draw_get_shading_runs)
{
    smoke_boot();
    draw_get_shading((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(draw_put_shading_runs)
{
    smoke_boot();
    draw_put_shading((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(draw_tree_like_ninja_runs)
{
    smoke_boot();
    draw_tree_like_ninja((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(draw_action_like_ninja_runs)
{
    fault_zeros = 1;
    smoke_boot();
    draw_action_like_ninja((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(draw_take_point_lights_runs)
{
    smoke_boot();
    draw_take_point_lights();
    smoke_frames(60);
}
