/* src/chaos/puddle.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/needs_data.txt): puddle_create,
 * puddle_move */
#include "check.h"

#include "chaos/puddle.c"

#include "src/smoke/smoke.h"

TEST(blob_place_runs)
{
    smoke_boot();
    blob_place(smoke_task(smoke_idle)->work, 0, 0);
    smoke_frames(60);
}

TEST(blob_draw_runs)
{
    smoke_boot();
    blob_draw((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(blob_draw_spread_runs)
{
    smoke_boot();
    blob_draw_spread((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}
