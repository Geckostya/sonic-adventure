/* modules/stg09/mud.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/mud.c"

#include "src/smoke/smoke.h"

TEST(mud_out_step_runs)
{
    smoke_run(mud_out_step, 60);
}

TEST(mud_get_level_runs)
{
    smoke_boot();
    mud_get_level();
    smoke_frames(60);
}

TEST(mud_set_level_runs)
{
    smoke_boot();
    mud_set_level(1.0F);
    smoke_frames(60);
}

TEST(mud_step_runs)
{
    smoke_run(mud_step, 60);
}
