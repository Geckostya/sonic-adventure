/* src/draw/text.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/needs_data.txt): text_print,
 * text_print_front, text_print_number, text_print_binary, text_print_hex,
 * text_print_float, text_printf, text_draw_cells */
#include "check.h"

#include "draw/text.c"

#include "src/smoke/smoke.h"

TEST(text_style_init_runs)
{
    smoke_boot();
    text_style_init((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(text_exit_runs)
{
    smoke_boot();
    text_exit();
    smoke_frames(60);
}

TEST(text_set_size_runs)
{
    smoke_boot();
    text_set_size(0);
    smoke_frames(60);
}

TEST(text_set_color_runs)
{
    smoke_boot();
    text_set_color(0);
    smoke_frames(60);
}
