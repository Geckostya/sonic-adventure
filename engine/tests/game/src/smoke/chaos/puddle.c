/* src/chaos/puddle.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "chaos/puddle.c"

#include "src/smoke/smoke.h"

TEST(blob_place_runs)
{
    smoke_boot();
    blob_place(smoke_placed(smoke_idle)->work, 0, 1);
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

TEST(puddle_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    puddle_create(0);
    smoke_frames(60);
}

TEST(puddle_move_runs)
{
    fault_zeros = 1;
    smoke_boot();
    puddle_move((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
