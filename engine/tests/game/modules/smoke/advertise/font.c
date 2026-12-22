/* modules/advertise/font.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/font.c"

#include "src/smoke/smoke.h"

TEST(advertise_font_load_runs)
{
    smoke_boot();
    advertise_font_load((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(advertise_font_release_runs)
{
    smoke_boot();
    advertise_font_release((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(advertise_font_init_runs)
{
    smoke_boot();
    advertise_font_init((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(advertise_font_use_runs)
{
    smoke_boot();
    advertise_font_use((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(advertise_font_set_color_runs)
{
    smoke_boot();
    advertise_font_set_color(0);
    smoke_frames(60);
}

TEST(advertise_font_set_colors_runs)
{
    smoke_boot();
    advertise_font_set_colors(0, 0, 0, 0);
    smoke_frames(60);
}

TEST(advertise_font_draw_char_runs)
{
    smoke_boot();
    advertise_font_draw_char(0, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(advertise_font_draw_string_runs)
{
    smoke_boot();
    advertise_font_draw_string((void *)&smoke_zeros, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(advertise_font_string_width_runs)
{
    smoke_boot();
    advertise_font_string_width((void *)&smoke_zeros);
    smoke_frames(60);
}
