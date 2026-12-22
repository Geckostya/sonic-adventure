/* modules/al_race/deal.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/deal.c"

#include "src/smoke/smoke.h"

TEST(deal_create_runs)
{
    smoke_boot();
    deal_create(0);
    smoke_frames(60);
}

TEST(deal_add_runs)
{
    smoke_boot();
    deal_add(smoke_placed(smoke_idle), (void *)smoke_noop, 0);
    smoke_frames(60);
}

TEST(deal_take_runs)
{
    smoke_boot();
    deal_take((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(deal_start_runs)
{
    smoke_boot();
    deal_start(smoke_placed(smoke_idle), (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(deal_step_runs)
{
    smoke_run(deal_step, 60);
}

TEST(deal_destroy_runs)
{
    smoke_run(deal_destroy, 60);
}
