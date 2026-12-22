/* modules/al_race/cracker.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/cracker.c"

#include "src/smoke/smoke.h"

TEST(cracker_init_runs)
{
    smoke_run(cracker_init, 60);
}

TEST(cracker_stop_runs)
{
    smoke_boot();
    cracker_stop();
    smoke_frames(60);
}

TEST(cracker_start_runs)
{
    smoke_boot();
    cracker_start();
    smoke_frames(60);
}

TEST(cracker_on_runs)
{
    smoke_boot();
    cracker_on();
    smoke_frames(60);
}
