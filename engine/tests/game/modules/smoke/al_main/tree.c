/* modules/al_main/tree.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/tree.c"

#include "src/smoke/smoke.h"

TEST(garden_tree_init_runs)
{
    smoke_run(garden_tree_init, 60);
}

TEST(garden_tree_step_runs)
{
    smoke_run(garden_tree_step, 60);
}

TEST(garden_tree_draw_runs)
{
    smoke_run(garden_tree_draw, 60);
}

TEST(garden_tree_destroy_runs)
{
    smoke_run(garden_tree_destroy, 60);
}

TEST(alife_fruit_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_fruit_create((void *)&smoke_zeros, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(garden_flower_step_runs)
{
    smoke_run(garden_flower_step, 60);
}
