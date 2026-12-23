/* modules/sboard/sand_rock.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "sboard/sand_rock.c"

#include "src/smoke/smoke.h"

TEST(sand_snake_statue_step_runs)
{
    smoke_run(sand_snake_statue_step, 60);
}

TEST(sand_rock_step_runs)
{
    smoke_run(sand_rock_step, 60);
}

TEST(sand_rocky_head_step_runs)
{
    smoke_run(sand_rocky_head_step, 60);
}
