/* modules/shooting/tornado.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "shooting/tornado.c"

#include "src/smoke/smoke.h"

TEST(shooting_player_step_runs)
{
    fault_zeros = 1;
    smoke_run(shooting_player_step, 60);
}

TEST(tornado_count_charge_runs)
{
    smoke_boot();
    tornado_count_charge();
    smoke_frames(60);
}
