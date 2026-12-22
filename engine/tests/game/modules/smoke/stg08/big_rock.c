/* modules/stg08/big_rock.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/big_rock.c"

#include "src/smoke/smoke.h"

TEST(big_rock_step_runs)
{
    smoke_run(big_rock_step, 60);
}
