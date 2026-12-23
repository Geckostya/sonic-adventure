/* modules/b_e101_r/effects.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_e101_r/effects.c"

#include "src/smoke/smoke.h"

TEST(e101_mk2_lightning_create_runs)
{
    smoke_boot();
    e101_mk2_lightning_create((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(e101_mk2_lightning_near_runs)
{
    smoke_boot();
    e101_mk2_lightning_near((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(e101_mk2_thrust_puff_runs)
{
    smoke_boot();
    e101_mk2_thrust_puff((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(e101_mk2_light_burst_runs)
{
    smoke_boot();
    e101_mk2_light_burst((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(e101_mk2_bomb_near_runs)
{
    smoke_boot();
    e101_mk2_bomb_near((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(e101_mk2_beam_sparks_init_runs)
{
    smoke_boot();
    e101_mk2_beam_sparks_init();
    smoke_frames(60);
}

TEST(e101_mk2_beam_sparks_clear_runs)
{
    smoke_boot();
    e101_mk2_beam_sparks_clear();
    smoke_frames(60);
}

TEST(e101_mk2_beam_sparks_runs)
{
    smoke_boot();
    e101_mk2_beam_sparks((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(e101_mk2_jets_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    e101_mk2_jets_create((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(e101_mk2_jets_destroy_runs)
{
    smoke_boot();
    e101_mk2_jets_destroy();
    smoke_frames(60);
}

TEST(e101_mk2_jets_set_state_runs)
{
    smoke_boot();
    e101_mk2_jets_set_state(0);
    smoke_frames(60);
}

TEST(e101_mk2_swat_sparks_kill_runs)
{
    smoke_boot();
    e101_mk2_swat_sparks_kill();
    smoke_frames(60);
}

TEST(e101_mk2_swat_sparks_init_runs)
{
    smoke_boot();
    e101_mk2_swat_sparks_init();
    smoke_frames(60);
}

TEST(e101_mk2_swat_sparks_clear_runs)
{
    smoke_boot();
    e101_mk2_swat_sparks_clear();
    smoke_frames(60);
}

TEST(e101_mk2_swat_sparks_runs)
{
    smoke_boot();
    e101_mk2_swat_sparks((void *)&smoke_zeros);
    smoke_frames(60);
}
