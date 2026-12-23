/* modules/shooting/shooting.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "shooting/shooting.c"

#include "src/smoke/smoke.h"

TEST(shooting_act1_step_runs)
{
    fault_zeros = 1;
    smoke_run(shooting_act1_step, 60);
}

TEST(shooting_act2_step_runs)
{
    fault_zeros = 1;
    smoke_run(shooting_act2_step, 60);
}

TEST(shooting_actors_clear_runs)
{
    smoke_boot();
    shooting_actors_clear();
    smoke_frames(60);
}

TEST(shooting_actors_add_runs)
{
    smoke_run(shooting_actors_add, 60);
}

TEST(shooting_event_playing_runs)
{
    smoke_boot();
    shooting_event_playing();
    smoke_frames(60);
}
