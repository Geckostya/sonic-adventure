/* src/object/item_box.c smoke: each exported function, a task function as a
 * placed root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/item_box.c"

#include "src/smoke/smoke.h"

TEST(item_box_create_runs)
{
    smoke_boot();
    item_box_create((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(item_box_step_runs)
{
    smoke_run(item_box_step, 60);
}
