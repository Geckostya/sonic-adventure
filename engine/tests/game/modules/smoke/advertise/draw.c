/* modules/advertise/draw.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/draw.c"

#include "src/smoke/smoke.h"

TEST(color_fade_in_runs)
{
    smoke_boot();
    color_fade_in(1.0F);
    smoke_frames(60);
}

TEST(color_fade_out_runs)
{
    smoke_boot();
    color_fade_out(1.0F);
    smoke_frames(60);
}

TEST(item_draw_runs)
{
    smoke_boot();
    item_draw(0, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(act_panel_draw_runs)
{
    smoke_boot();
    act_panel_draw(1.0F, 1.0F, 1.0F, 0);
    smoke_frames(60);
}

TEST(b_chnam_draw_runs)
{
    smoke_boot();
    b_chnam_draw(0, 0, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(m_chnam_draw_runs)
{
    smoke_boot();
    m_chnam_draw(0, 0, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(tx_chnam_draw_runs)
{
    smoke_boot();
    tx_chnam_draw(0, 0, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(fscmn_draw_runs)
{
    smoke_boot();
    fscmn_draw(0, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(suuji_draw_runs)
{
    smoke_boot();
    suuji_draw(0, 0, 0, 1.0F, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(suuji_draw_all_runs)
{
    smoke_boot();
    suuji_draw_all(0, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(new16no_draw_runs)
{
    smoke_boot();
    new16no_draw(0, 0, 0, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(new16no_draw_all_runs)
{
    smoke_boot();
    new16no_draw_all(0, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(ava_emblem_draw_runs)
{
    smoke_boot();
    ava_emblem_draw(1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(scroll_arrow_draw_runs)
{
    smoke_boot();
    scroll_arrow_draw(0, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(time_draw_runs)
{
    smoke_boot();
    time_draw((void *)&smoke_zeros, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(time_draw_hundredths_runs)
{
    smoke_boot();
    time_draw_hundredths((void *)&smoke_zeros, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}
