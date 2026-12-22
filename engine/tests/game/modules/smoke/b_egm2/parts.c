/* modules/b_egm2/parts.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm2/parts.c"

#include "src/smoke/smoke.h"

TEST(egg_walker_shapes_init_runs)
{
    smoke_run(egg_walker_shapes_init, 60);
}

TEST(egg_walker_parts_update_runs)
{
    fault_zeros = 1;
    smoke_run(egg_walker_parts_update, 60);
}

TEST(egg_walker_body_matrix_runs)
{
    smoke_boot();
    egg_walker_body_matrix();
    smoke_frames(60);
}

TEST(egg_walker_feet_attack_runs)
{
    smoke_boot();
    egg_walker_feet_attack(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(egg_walker_part_pos_runs)
{
    smoke_boot();
    egg_walker_part_pos(0);
    smoke_frames(60);
}
