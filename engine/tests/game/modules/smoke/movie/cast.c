/* modules/movie/cast.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/cast.c"

#include "src/smoke/smoke.h"

TEST(cast_draw_runs)
{
    smoke_boot();
    cast_draw(0);
    smoke_frames(60);
}

TEST(cast_load_runs)
{
    smoke_boot();
    cast_load();
    smoke_frames(60);
}

TEST(cast_free_runs)
{
    smoke_boot();
    cast_free();
    smoke_frames(60);
}
