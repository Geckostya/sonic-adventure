/* modules/al_race/bugle.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/bugle.c"

#include "src/smoke/smoke.h"

TEST(bugle_init_runs)
{
    smoke_run(bugle_init, 60);
}

TEST(bugle_tell_runs)
{
    smoke_boot();
    bugle_tell(smoke_placed(smoke_idle), smoke_placed(smoke_idle), 0);
    smoke_frames(60);
}
