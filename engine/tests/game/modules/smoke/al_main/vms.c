/* modules/al_main/vms.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/vms.c"

#include "src/smoke/smoke.h"

TEST(vms_init_runs)
{
    smoke_run(vms_init, 60);
}

TEST(card_admit_type_runs)
{
    smoke_boot();
    card_admit_type((void *)&smoke_zeros);
    smoke_frames(60);
}
