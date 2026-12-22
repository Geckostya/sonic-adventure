/* modules/al_race/flower.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/flower.c"

#include "src/smoke/smoke.h"

TEST(white_flower_init_runs)
{
    smoke_run(white_flower_init, 60);
}

TEST(purple_flower_init_runs)
{
    smoke_run(purple_flower_init, 60);
}
