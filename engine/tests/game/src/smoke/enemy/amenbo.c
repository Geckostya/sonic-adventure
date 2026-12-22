/* src/enemy/amenbo.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "enemy/amenbo.c"
#include "enemy/enemy.c"

#include "src/smoke/smoke.h"

TEST(amenbo_start_runs)
{
    fault_zeros = 1;
    smoke_run(amenbo_start, 60);
}
