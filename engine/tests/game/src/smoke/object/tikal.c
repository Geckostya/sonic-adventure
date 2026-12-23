/* src/object/tikal.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/tikal.c"

#include "src/smoke/smoke.h"

TEST(tikal_init_runs)
{
    smoke_run(tikal_init, 60);
}

TEST(tikal_hint_create_runs)
{
    smoke_boot();
    tikal_hint_create((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(tikal_hint_end_runs)
{
    smoke_boot();
    tikal_hint_end();
    smoke_frames(60);
}
