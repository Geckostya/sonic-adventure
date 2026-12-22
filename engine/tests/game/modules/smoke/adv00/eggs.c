/* modules/adv00/eggs.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/eggs.c"

#include "src/smoke/smoke.h"

TEST(real_egg_init_runs)
{
    smoke_run(real_egg_init, 60);
}

TEST(fake_egg_init_runs)
{
    smoke_run(fake_egg_init, 60);
}
