/* modules/al_race/streamer.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/streamer.c"

#include "src/smoke/smoke.h"

TEST(streamers_init_runs)
{
    smoke_boot();
    streamers_init();
    smoke_frames(60);
}

TEST(streamer_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    streamer_create((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
