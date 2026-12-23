/* modules/al_race/watering_can.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/watering_can.c"

#include "src/smoke/smoke.h"

TEST(watering_can_init_runs)
{
    smoke_run(watering_can_init, 60);
}

TEST(watering_can_tell_runs)
{
    smoke_boot();
    watering_can_tell(smoke_placed(smoke_idle), smoke_placed(smoke_idle), 0);
    smoke_frames(60);
}
