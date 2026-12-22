/* modules/adv02/sand_entry.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/sand_entry.c"

#include "src/smoke/smoke.h"

TEST(sand_entry_step_runs)
{
    smoke_run(sand_entry_step, 60);
}
