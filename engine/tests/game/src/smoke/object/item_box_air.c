/* src/object/item_box_air.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/item_box_air.c"

#include "src/smoke/smoke.h"

TEST(item_box_air_create_runs)
{
    smoke_boot();
    item_box_air_create((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(item_box_air_step_runs)
{
    smoke_run(item_box_air_step, 60);
}

TEST(item_reset_runs)
{
    smoke_boot();
    item_reset();
    smoke_frames(60);
}

TEST(item_show_runs)
{
    smoke_boot();
    item_show(0);
    smoke_frames(60);
}

TEST(item_explosion_start_runs)
{
    smoke_boot();
    item_explosion_start((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(item_explosion_reaches_runs)
{
    smoke_boot();
    item_explosion_reaches((void *)&smoke_zeros);
    smoke_frames(60);
}
