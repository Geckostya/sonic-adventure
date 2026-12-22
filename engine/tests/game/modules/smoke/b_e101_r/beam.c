/* modules/b_e101_r/beam.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_e101_r/beam.c"

#include "src/smoke/smoke.h"

TEST(e101_mk2_beam_init_runs)
{
    fault_zeros = 1;
    smoke_boot();
    e101_mk2_beam_init();
    smoke_frames(60);
}

TEST(e101_mk2_beam_clear_runs)
{
    smoke_boot();
    e101_mk2_beam_clear();
    smoke_frames(60);
}

TEST(e101_mk2_beam_set_state_runs)
{
    smoke_boot();
    e101_mk2_beam_set_state(smoke_placed(smoke_idle), 0);
    smoke_frames(60);
}

TEST(e101_mk2_beam_aim_runs)
{
    smoke_boot();
    e101_mk2_beam_aim(smoke_placed(smoke_idle), (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(e101_mk2_beam_create_runs)
{
    smoke_boot();
    e101_mk2_beam_create((void *)&smoke_zeros);
    smoke_frames(60);
}
