/* src/object/level_item.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/level_item.c"

#include "src/smoke/smoke.h"

TEST(level_item_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    level_item_create(0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(level_item_step_runs)
{
    fault_zeros = 1;
    smoke_run(level_item_step, 60);
}
