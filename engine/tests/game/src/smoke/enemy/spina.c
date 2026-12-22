/* src/enemy/spina.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "enemy/spina.c"
#include "enemy/enemy.c"

#include "src/smoke/smoke.h"

TEST(spina_keep_low_runs)
{
    smoke_boot();
    spina_keep_low(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(spina_a_step_runs)
{
    smoke_run(spina_a_step, 60);
}

TEST(spina_b_step_runs)
{
    smoke_run(spina_b_step, 60);
}

TEST(spina_c_step_runs)
{
    smoke_run(spina_c_step, 60);
}
