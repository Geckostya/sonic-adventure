/* modules/sboard/sand_jump.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "sboard/sand_jump.c"

#include "src/smoke/smoke.h"

TEST(sand_jump_step_runs)
{
    smoke_run(sand_jump_step, 60);
}
