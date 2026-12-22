/* modules/al_race/props.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/props.c"

#include "src/smoke/smoke.h"

TEST(start_mark_init_runs)
{
    smoke_run(start_mark_init, 60);
}

TEST(small_screen_init_runs)
{
    smoke_run(small_screen_init, 60);
}

TEST(islet_init_runs)
{
    smoke_run(islet_init, 60);
}
