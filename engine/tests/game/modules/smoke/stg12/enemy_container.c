/* modules/stg12/enemy_container.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/enemy_container.c"

#include "src/smoke/smoke.h"

TEST(enemy_container_step_runs)
{
    smoke_run(enemy_container_step, 60);
}
