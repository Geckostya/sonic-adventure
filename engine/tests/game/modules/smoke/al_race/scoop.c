/* modules/al_race/scoop.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/scoop.c"

#include "src/smoke/smoke.h"

TEST(scoop_init_runs)
{
    smoke_run(scoop_init, 60);
}

TEST(scoop_tell_runs)
{
    smoke_boot();
    scoop_tell(smoke_placed(smoke_idle), smoke_placed(smoke_idle), 0);
    smoke_frames(60);
}
