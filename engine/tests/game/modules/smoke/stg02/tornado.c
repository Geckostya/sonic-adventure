/* modules/stg02/tornado.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): windy_tornado_step */
#include "check.h"

#include "stg02/tornado.c"

#include "src/smoke/smoke.h"

TEST(windy_tornado_distance_runs)
{
    smoke_boot();
    windy_tornado_distance((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(windy_tornado_get_pos_runs)
{
    smoke_boot();
    windy_tornado_get_pos((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(windy_tornado_done_runs)
{
    smoke_boot();
    windy_tornado_done();
    smoke_frames(60);
}
