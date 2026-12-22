/* modules/stg09/gold.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/gold.c"

#include "src/smoke/smoke.h"

TEST(gold_heap_step_runs)
{
    smoke_run(gold_heap_step, 60);
}

TEST(gold_heap_get_rings_runs)
{
    smoke_boot();
    gold_heap_get_rings();
    smoke_frames(60);
}

TEST(gold_heap_set_rings_runs)
{
    smoke_boot();
    gold_heap_set_rings(0);
    smoke_frames(60);
}

TEST(gold_wall_step_runs)
{
    smoke_run(gold_wall_step, 60);
}
