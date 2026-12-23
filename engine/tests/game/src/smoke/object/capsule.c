/* src/object/capsule.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/capsule.c"

#include "src/smoke/smoke.h"

TEST(capsule_get_player_runs)
{
    smoke_boot();
    capsule_get_player();
    smoke_frames(60);
}

TEST(capsule_reset_runs)
{
    smoke_boot();
    capsule_reset();
    smoke_frames(60);
}

TEST(capsule_start_runs)
{
    smoke_run(capsule_start, 60);
}

TEST(capsule_test_active_runs)
{
    smoke_boot();
    capsule_test_active();
    smoke_frames(60);
}

TEST(capsule_get_runs)
{
    smoke_boot();
    capsule_get();
    smoke_frames(60);
}
