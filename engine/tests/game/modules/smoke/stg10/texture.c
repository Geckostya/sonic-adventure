/* modules/stg10/texture.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/texture.c"

#include "src/smoke/smoke.h"

TEST(final_texture_panel_step_runs)
{
    smoke_run(final_texture_panel_step, 60);
}

TEST(final_texture_start_runs)
{
    smoke_boot();
    final_texture_start();
    smoke_frames(60);
}

TEST(final_texture_hold_runs)
{
    smoke_boot();
    final_texture_hold();
    smoke_frames(60);
}

TEST(final_texture_release_runs)
{
    smoke_boot();
    final_texture_release();
    smoke_frames(60);
}
