/* modules/adv02/crowd.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/crowd.c"

#include "src/smoke/smoke.h"

TEST(mystic_ruins_messages_load_runs)
{
    smoke_boot();
    mystic_ruins_messages_load();
    smoke_frames(60);
}

TEST(crowd_person_init_runs)
{
    smoke_run(crowd_person_init, 60);
}
