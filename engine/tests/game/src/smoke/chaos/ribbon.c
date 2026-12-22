/* src/chaos/ribbon.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "chaos/ribbon.c"

#include "src/smoke/smoke.h"

TEST(ribbon_update_runs)
{
    smoke_boot();
    ribbon_update();
    smoke_frames(60);
}

TEST(ribbon_spawn_runs)
{
    smoke_boot();
    ribbon_spawn();
    smoke_frames(60);
}

TEST(ribbon_place_nodes_runs)
{
    smoke_boot();
    ribbon_place_nodes();
    smoke_frames(60);
}

TEST(ribbon_init_runs)
{
    smoke_boot();
    ribbon_init(smoke_task(smoke_idle)->work, (void *)&smoke_zeros,
                (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(ribbon_free_runs)
{
    smoke_boot();
    ribbon_free();
    smoke_frames(60);
}

TEST(ribbon_set_extra_rate_runs)
{
    smoke_boot();
    ribbon_set_extra_rate(1.0F);
    smoke_frames(60);
}
