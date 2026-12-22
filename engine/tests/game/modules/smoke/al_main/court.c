/* modules/al_main/court.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/court.c"

#include "src/smoke/smoke.h"

TEST(alife_court_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_court(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_partner_runs)
{
    smoke_boot();
    alife_partner(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_breed_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_breed(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
