/* modules/stg01/big_rock.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/big_rock.c"

#include "src/smoke/smoke.h"

TEST(beach_big_rock_init_runs)
{
    smoke_run(beach_big_rock_init, 60);
}

TEST(beach_big_rock_child_init_runs)
{
    smoke_run(beach_big_rock_child_init, 60);
}
