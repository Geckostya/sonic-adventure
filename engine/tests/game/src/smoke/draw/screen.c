/* src/draw/screen.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "draw/screen.c"

#include "src/smoke/smoke.h"

TEST(screen_quad_init_runs)
{
    smoke_boot();
    screen_quad_init();
    smoke_frames(60);
}

TEST(screen_quad_get_tint_runs)
{
    smoke_boot();
    screen_quad_get_tint();
    smoke_frames(60);
}

TEST(screen_quad_color_runs)
{
    smoke_boot();
    screen_quad_color(0);
    smoke_frames(60);
}

TEST(screen_quad_colors_runs)
{
    smoke_boot();
    screen_quad_colors(0, 0, 0, 0);
    smoke_frames(60);
}

TEST(screen_quad_get_colors_runs)
{
    smoke_boot();
    screen_quad_get_colors((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(screen_quad_tint_runs)
{
    smoke_boot();
    screen_quad_tint(0);
    smoke_frames(60);
}

TEST(screen_quad_set_translucent_runs)
{
    smoke_boot();
    screen_quad_set_translucent(0);
    smoke_frames(60);
}

TEST(screen_quad_draw_runs)
{
    fault_zeros = 1;
    smoke_boot();
    screen_quad_draw(0, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(screen_quad_draw_sized_runs)
{
    fault_zeros = 1;
    smoke_boot();
    screen_quad_draw_sized(0, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(screen_quad_draw_scaled_runs)
{
    fault_zeros = 1;
    smoke_boot();
    screen_quad_draw_scaled(0, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(screen_quad_draw_matrix_runs)
{
    fault_zeros = 1;
    smoke_boot();
    screen_quad_draw_matrix(0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(screen_parts_draw_runs)
{
    smoke_boot();
    screen_parts_draw((void *)&smoke_zeros, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(screen_blend_alpha_runs)
{
    smoke_boot();
    screen_blend_alpha();
    smoke_frames(60);
}

TEST(screen_blend_runs)
{
    smoke_boot();
    screen_blend(0, 0);
    smoke_frames(60);
}

TEST(screen_viewer_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    screen_viewer_create((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(screen_texture_size_runs)
{
    fault_zeros = 1;
    smoke_boot();
    screen_texture_size((void *)&smoke_zeros, 0, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(screen_texture_index_runs)
{
    fault_zeros = 1;
    smoke_boot();
    screen_texture_index((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(screen_bitmap_draw_runs)
{
    smoke_boot();
    screen_bitmap_draw((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(screen_cover_set_color_runs)
{
    smoke_boot();
    screen_cover_set_color(0);
    smoke_frames(60);
}

TEST(screen_cover_show_runs)
{
    smoke_boot();
    screen_cover_show(0);
    smoke_frames(60);
}

TEST(screen_cover_draw_runs)
{
    smoke_boot();
    screen_cover_draw(1.0F);
    smoke_frames(60);
}

TEST(screen_view_from_task_runs)
{
    smoke_run(screen_view_from_task, 60);
}

TEST(screen_palette_grays_runs)
{
    smoke_boot();
    screen_palette_grays(0);
    smoke_frames(60);
}

TEST(screen_palettes_grays_runs)
{
    smoke_boot();
    screen_palettes_grays();
    smoke_frames(60);
}

TEST(screen_box_draw_runs)
{
    fault_zeros = 1;
    smoke_boot();
    screen_box_draw(1.0F, 1.0F, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(screen_band_draw_runs)
{
    smoke_boot();
    screen_band_draw(1.0F, 1.0F, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}
