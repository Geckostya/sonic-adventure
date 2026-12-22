/* src/enemy/hiyoko.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "enemy/hiyoko.c"
#include "enemy/enemy.c"

#include "src/smoke/smoke.h"

TEST(hiyoko_step_runs)
{
    smoke_run(hiyoko_step, 60);
}
