/* modules/al_race/zone.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/zone.c"

#include "src/smoke/smoke.h"

TEST(zone_init_runs)
{
    smoke_run(zone_init, 60);
}

TEST(zone_destroy_runs)
{
    smoke_run(zone_destroy, 60);
}
