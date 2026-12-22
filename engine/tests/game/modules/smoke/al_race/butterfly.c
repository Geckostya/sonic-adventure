/* modules/al_race/butterfly.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/butterfly.c"

#include "src/smoke/smoke.h"

TEST(butterflies_init_runs)
{
    smoke_boot();
    butterflies_init();
    smoke_frames(60);
}

TEST(butterfly_init_runs)
{
    smoke_run(butterfly_init, 60);
}
