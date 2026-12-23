/* modules/b_egm2/hints.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm2/hints.c"

#include "src/smoke/smoke.h"

TEST(egg_walker_smoke_reset_runs)
{
    smoke_boot();
    egg_walker_smoke_reset();
    smoke_frames(60);
}

TEST(egg_walker_smoke_hold_runs)
{
    smoke_boot();
    egg_walker_smoke_hold();
    smoke_frames(60);
}

TEST(egg_walker_smoke_step_runs)
{
    smoke_boot();
    egg_walker_smoke_step();
    smoke_frames(60);
}

TEST(egg_walker_voice_runs)
{
    smoke_boot();
    egg_walker_voice(0);
    smoke_frames(60);
}

TEST(egg_walker_hint_legs_runs)
{
    smoke_boot();
    egg_walker_hint_legs();
    smoke_frames(60);
}

TEST(egg_walker_hint_cockpit_runs)
{
    smoke_boot();
    egg_walker_hint_cockpit();
    smoke_frames(60);
}

TEST(egg_walker_hint_end_runs)
{
    smoke_boot();
    egg_walker_hint_end();
    smoke_frames(60);
}

TEST(egg_walker_count_fall_runs)
{
    smoke_boot();
    egg_walker_count_fall();
    smoke_frames(60);
}
