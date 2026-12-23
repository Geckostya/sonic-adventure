/* modules/al_race/stream.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/stream.c"

#include "src/smoke/smoke.h"

TEST(streams_create_runs)
{
    smoke_boot();
    streams_create();
    smoke_frames(60);
}
