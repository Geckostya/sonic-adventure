/* modules/summary/tutorial.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "summary/tutorial.c"

#include "src/smoke/smoke.h"

TEST(tutorial_load_textures_runs)
{
    smoke_boot();
    tutorial_load_textures(0);
    smoke_frames(60);
}

TEST(tutorial_release_textures_runs)
{
    smoke_boot();
    tutorial_release_textures(0);
    smoke_frames(60);
}

TEST(tutorial_parts_draw_runs)
{
    smoke_boot();
    tutorial_parts_draw((void *)&smoke_zeros, 0, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(tutorial_create_runs)
{
    smoke_boot();
    tutorial_create(0, 0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(tutorial_find_page_runs)
{
    smoke_boot();
    tutorial_find_page(smoke_placed(smoke_idle), 0);
    smoke_frames(60);
}

TEST(tutorial_controls_runs)
{
    fault_zeros = 1;
    smoke_boot();
    tutorial_controls(smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(tutorial_get_page_runs)
{
    smoke_boot();
    tutorial_get_page(smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(tutorial_set_page_runs)
{
    smoke_boot();
    tutorial_set_page(smoke_placed(smoke_idle), 0);
    smoke_frames(60);
}

TEST(tutorial_set_next_runs)
{
    smoke_boot();
    tutorial_set_next(smoke_placed(smoke_idle), 0);
    smoke_frames(60);
}

TEST(tutorial_get_mode_runs)
{
    smoke_boot();
    tutorial_get_mode(smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(tutorial_set_mode_runs)
{
    smoke_boot();
    tutorial_set_mode(smoke_placed(smoke_idle), 0);
    smoke_frames(60);
}

TEST(tutorial_turn_runs)
{
    smoke_boot();
    tutorial_turn(smoke_placed(smoke_idle), 0);
    smoke_frames(60);
}
