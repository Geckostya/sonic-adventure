/* modules/b_egm1/ground.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm1/ground.c"

#include "src/smoke/smoke.h"

TEST(egg_hornet_node_matrix_runs)
{
    fault_zeros = 1;
    smoke_boot();
    egg_hornet_node_matrix(smoke_placed(smoke_idle), 0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(egg_hornet_shadow_runs)
{
    fault_zeros = 1;
    smoke_run(egg_hornet_shadow, 60);
}

TEST(dust_ring_create_runs)
{
    smoke_boot();
    dust_ring_create((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(dust_ring_set_mode_runs)
{
    fault_zeros = 1;
    smoke_boot();
    dust_ring_set_mode(0);
    smoke_frames(60);
}

TEST(landing_puffs_runs)
{
    smoke_boot();
    landing_puffs((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(clods_create_runs)
{
    smoke_boot();
    clods_create((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(clods_set_mode_runs)
{
    fault_zeros = 1;
    smoke_boot();
    clods_set_mode(0);
    smoke_frames(60);
}
