/* modules/b_chaos2/ball.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos2/ball.c"

#include "src/smoke/smoke.h"

TEST(chaos2_round_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos2_round(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chaos2_bounce_runs)
{
    smoke_boot();
    chaos2_bounce(smoke_placed(smoke_idle), (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chaos2_burst_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos2_burst(smoke_placed(smoke_idle), smoke_placed(smoke_idle)->work, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chaos2_shadow_draw_runs)
{
    smoke_boot();
    chaos2_shadow_draw((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}
