/* modules/minicart/cart_time_draw.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "minicart/cart_time_draw.c"

#include "src/smoke/smoke.h"

TEST(cart_time_draw_label_runs)
{
    smoke_boot();
    cart_time_draw_label();
    smoke_frames(60);
}

TEST(cart_time_draw_runs)
{
    smoke_boot();
    cart_time_draw(0);
    smoke_frames(60);
}

TEST(cart_time_draw_final_runs)
{
    smoke_boot();
    cart_time_draw_final(0, 0);
    smoke_frames(60);
}

TEST(cart_time_draw_gap_runs)
{
    smoke_boot();
    cart_time_draw_gap(0, 0);
    smoke_frames(60);
}
