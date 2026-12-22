/* modules/sboard/rolling_rock.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "sboard/rolling_rock.c"

#include "src/smoke/smoke.h"

TEST(rolling_rock_a_create_runs)
{
    smoke_boot();
    rolling_rock_a_create();
    smoke_frames(60);
}

TEST(rolling_rock_b_create_runs)
{
    smoke_boot();
    rolling_rock_b_create();
    smoke_frames(60);
}

TEST(rolling_rock_c_create_runs)
{
    smoke_boot();
    rolling_rock_c_create();
    smoke_frames(60);
}
