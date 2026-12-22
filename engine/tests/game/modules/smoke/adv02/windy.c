/* modules/adv02/windy.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/windy.c"

#include "src/smoke/smoke.h"

TEST(windy_entrance_step_runs)
{
    smoke_run(windy_entrance_step, 60);
}

TEST(windy_cave_up_step_runs)
{
    smoke_run(windy_cave_up_step, 60);
}

TEST(windy_cave_down_step_runs)
{
    smoke_run(windy_cave_down_step, 60);
}

TEST(windy_leaf_2_step_runs)
{
    smoke_run(windy_leaf_2_step, 60);
}

TEST(windy_board_step_runs)
{
    smoke_run(windy_board_step, 60);
}

TEST(windy_leaf_1_step_runs)
{
    smoke_run(windy_leaf_1_step, 60);
}
