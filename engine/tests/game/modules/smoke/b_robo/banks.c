/* modules/b_robo/banks.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_robo/banks.c"

#include "src/smoke/smoke.h"

TEST(erobo_load_runs)
{
    smoke_boot();
    erobo_load();
    smoke_frames(60);
}

TEST(erobo_release_runs)
{
    smoke_boot();
    erobo_release();
    smoke_frames(60);
}
