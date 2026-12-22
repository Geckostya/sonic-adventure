/* src/object/panel.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/needs_data.txt): panel_jump */
#include "check.h"

#include "object/panel.c"

#include "src/smoke/smoke.h"

TEST(panel_reset_runs)
{
    smoke_boot();
    panel_reset();
    smoke_frames(60);
}

TEST(panel_touched_runs)
{
    smoke_boot();
    panel_touched(smoke_task(smoke_idle)->work);
    smoke_frames(60);
}

TEST(panel_jump_ready_or_idle_runs)
{
    smoke_boot();
    panel_jump_ready_or_idle(smoke_task(smoke_idle)->work);
    smoke_frames(60);
}

TEST(panel_fly_runs)
{
    smoke_boot();
    panel_fly(smoke_task(smoke_idle)->work, (void *)&smoke_zeros,
              (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(panel_get_left_runs)
{
    smoke_boot();
    panel_get_left();
    smoke_frames(60);
}

TEST(panel_start_runs)
{
    smoke_run(panel_start, 60);
}
